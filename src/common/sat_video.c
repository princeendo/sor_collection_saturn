#include "sat_video.h"

#include <stdarg.h>
#include <string.h>

#include "sat_loading.h"

#define BACKDROP_ADDR VDP2_VRAM_ADDR(3, 0x01FFFE)
#define VDP1_PTMR     0x25D00004UL
#define VDP1_EDSR     0x25D00010UL
#define VDP1_EDSR_CEF 0x0002u
#define VDP2_TVMD     0x25F80000UL
#define VDP2_EXTEN    0x25F80002UL
#define VDP2_VCNT     0x25F8000AUL

typedef struct {
    volatile uint16_t *dst;
    const uint16_t *src;
    uint32_t words;
} queue_entry_t;

static queue_entry_t s_queue[SAT_VIDEO_QUEUE];
static volatile uint32_t s_queue_count;
static volatile bool s_commit_ready;
static uint16_t s_backdrop;
static volatile bool s_backdrop_ready;
static sat_video_stats_t s_stats;
#ifndef SOR_GAME_ID
static volatile uint16_t s_vin_ticks; /* timer when the last commit's VBlank came to its writes */
#endif
static vdp1_cmdt_t s_base[3] __aligned(32);
static bool s_text;
static vdp2_registers_t s_text_regs; /* VDP2 as the first sat_video_init left it, or the first sat_video_text_init */
static bool s_kept;
static bool s_v1_at_commit; /* Yaul's variable interval: plot at the commit */
static bool s_v1_swap_due;  /* the plot had ended at the last VBlank-in: its frame change comes at the next VBlank-out */

/*
 * Yaul's variable interval erases the VDP1 frame buffer only in VBlank
 * (TVMR.VBE with FBCR 3): before the VBlank ends, a 320-wide erase gets
 * through about 197 of the 224 lines in Mednafen (D-113) and about 191 on
 * a console (D-155), and the rows below keep old sprites. Manual mode
 * cannot also erase during display on the VBlank that changes the buffers.
 * So in that mode a list starts with a polygon that clears the bottom rows
 * (from V1_CLEAR_FIRST_ROW: 15 rows, about 3 lines of time, above the
 * console's end), in the erase colour (0, transparent to VDP2), whenever
 * the list last plotted into the same buffer reached those rows. A list
 * that did not leaves them clear, and the polygon's VDP1 time is saved
 * (title and menu frames, where a frame near 100% busy commits late).
 */
#define V1_CLEAR_FIRST_ROW 176
#define V1_CLEAR_CMDS      3u
static vdp1_cmdt_t s_v1_clear[V1_CLEAR_CMDS] __aligned(32);
static int16_t s_v1_bottom[2]; /* lowest row each buffer's last list reached */
static uint8_t s_v1_draw;      /* the buffer the next plot draws into */

static int16_t
max4(int16_t a, int16_t b, int16_t c, int16_t d)
{
    const int16_t ab = a > b ? a : b;
    const int16_t cd = c > d ? c : d;
    return ab > cd ? ab : cd;
}

/* The lowest frame buffer row a list can draw (-1 for none); the screen
 * height when it cannot tell (a jump, a scaled sprite). */
static int16_t
v1_list_bottom(const vdp1_cmdt_t *c, uint16_t count)
{
    int32_t local_y = 0;
    int32_t bottom = -1;
    for (uint16_t i = 0; i < count; i++, c++) {
        const uint16_t ctrl = c->cmd_ctrl;
        int32_t y;
        if ((ctrl & 0x8000u) != 0u) {
            break;                              /* end */
        }
        if ((ctrl & 0x7000u) != 0u) {
            return SAT_VIDEO_HEIGHT;            /* jump or skip */
        }
        switch (ctrl & 0x000Fu) {
        case 0x0u:                              /* normal sprite */
            y = local_y + c->cmd_ya + (int32_t)(c->cmd_size & 0xFFu) - 1;
            break;
        case 0x2u: case 0x3u:                   /* distorted sprite */
        case 0x4u: case 0x5u: case 0x6u: case 0x7u: /* polygon, polyline, line */
            y = local_y + max4(c->cmd_ya, c->cmd_yb, c->cmd_yc, c->cmd_yd);
            break;
        case 0xAu: case 0xBu:                   /* local coordinates */
            local_y = c->cmd_ya;
            continue;
        case 0x8u: case 0x9u:                   /* clipping */
            continue;
        default:
            return SAT_VIDEO_HEIGHT;            /* scaled sprite */
        }
        if (y > bottom) {
            bottom = y;
        }
    }
    return (int16_t)(bottom >= SAT_VIDEO_HEIGHT ? SAT_VIDEO_HEIGHT : bottom);
}

static void
v1_clear_build(void)
{
    const int16_vec2_t clip = INT16_VEC2_INITIALIZER(SAT_VIDEO_WIDTH - 1, SAT_VIDEO_HEIGHT - 1);
    const int16_vec2_t origin = INT16_VEC2_INITIALIZER(0, 0);
    const int16_vec2_t quad[4] = {
        INT16_VEC2_INITIALIZER(0, V1_CLEAR_FIRST_ROW),
        INT16_VEC2_INITIALIZER(SAT_VIDEO_WIDTH - 1, V1_CLEAR_FIRST_ROW),
        INT16_VEC2_INITIALIZER(SAT_VIDEO_WIDTH - 1, SAT_VIDEO_HEIGHT - 1),
        INT16_VEC2_INITIALIZER(0, SAT_VIDEO_HEIGHT - 1),
    };
    vdp1_cmdt_draw_mode_t mode = { .raw = 0u };
    mode.bits.trans_pixel_disable = 1; /* colour 0 is drawn, not skipped */
    mode.bits.end_code_disable = 1;
    mode.bits.pre_clipping_disable = 1;
    mode.bits.color_mode = 5;          /* RGB: the colour word is the pixel */

    memset(s_v1_clear, 0, sizeof(s_v1_clear));
    vdp1_cmdt_system_clip_coord_set(&s_v1_clear[0]);
    vdp1_cmdt_param_vertex_set(&s_v1_clear[0], CMDT_VTX_SYSTEM_CLIP, &clip);
    vdp1_cmdt_local_coord_set(&s_v1_clear[1]);
    vdp1_cmdt_param_vertex_set(&s_v1_clear[1], CMDT_VTX_LOCAL_COORD, &origin);
    vdp1_cmdt_polygon_set(&s_v1_clear[2]);
    vdp1_cmdt_param_draw_mode_set(&s_v1_clear[2], mode);
    vdp1_cmdt_param_color_set(&s_v1_clear[2], (color_rgb1555_t){ .raw = 0u });
    vdp1_cmdt_param_vertices_set(&s_v1_clear[2], quad);
}

/* Commands 0-2 of the table; the VDP1 is idle when this runs. */
static void
v1_clear_put(void)
{
    volatile uint32_t *dst = (volatile uint32_t *)VDP1_VRAM(0);
    const uint32_t *src = (const uint32_t *)(const void *)s_v1_clear;
    for (uint32_t w = 0; w < sizeof(s_v1_clear) / 4u; w++) {
        dst[w] = src[w];
    }
}

static void
commit_staged(void)
{
    for (uint32_t n = 0; n < s_queue_count; n++) {
        volatile uint16_t *dst = s_queue[n].dst;
        const uint16_t *src = s_queue[n].src;
        const uint32_t words = s_queue[n].words;
        if ((((uintptr_t)dst | (uintptr_t)src) & 3u) == 0u && (words & 1u) == 0u) {
            /* Long writes: one SH-2 bus access for two words. */
            volatile uint32_t *dl = (volatile uint32_t *)(volatile void *)dst;
            const uint32_t *sl = (const uint32_t *)(const void *)src;
            for (uint32_t w = 0; w < words / 2u; w++) {
                dl[w] = sl[w];
            }
            continue;
        }
        for (uint32_t w = 0; w < words; w++) {
            dst[w] = src[w];
        }
    }
    s_queue_count = 0u;
    if (s_backdrop_ready) {
        *(volatile uint16_t *)BACKDROP_ADDR = s_backdrop;
        s_backdrop_ready = false;
    }
}

/* The scanline now (reading EXTEN latches HCNT and VCNT while
 * EXTEN.EXLTEN is 0, as Yaul leaves it). */
static uint16_t
vcnt(void)
{
    (void)MEMORY_READ(16, VDP2_EXTEN);
    return MEMORY_READ(16, VDP2_VCNT);
}

/* The SCU sprite draw end interrupt: when a plot ended. Yaul does not use
 * it (its render callback runs from the VBlank-in handler, once EDSR.CEF
 * is seen), so this handler is the only one; it does no multiply (the
 * MACH/MACL guard covers vectors 0x40-0x47 only). */
static void
on_v1_end(void)
{
    const uint32_t k = s_stats.v1_ends + 1u;
    sat_video_mark_t *const m = &s_stats.v1_end[k % SAT_VIDEO_V1_ENDS];
    m->vcnt = vcnt();
    m->vblank = s_stats.vblank_in;
    s_stats.v1_ends = k;
}

#if defined(SOR_GAME_ID) && SOR_GAME_ID == 1
/* A VBlank has room for some 17,000 words. A screen's load is 55,000: written over the lit
 * picture, it would show a part of both screens for a frame. The display stays off for that
 * frame, as the cartridge's is while it loads. In play a frame is under 6,000 words. */
#define BLANK_WORDS 12288u
#define TVMD_DISP 0x8000u
static bool s_blanked;

static void
blank_long_commit(void)
{
    uint32_t words = 0u;
    for (uint32_t n = 0; n < s_queue_count; n++) {
        words += s_queue[n].words;
    }
    if (words > BLANK_WORDS) {
        MEMORY_WRITE(16, VDP2_TVMD, MEMORY_READ(16, VDP2_TVMD) & (uint16_t)~TVMD_DISP);
        s_blanked = true;
        s_stats.blanked++;
    }
}
#endif

void
sat_video_on_vblank_in(void *context)
{
    (void)context;
#if defined(SOR_GAME_ID) && SOR_GAME_ID == 1
    if (s_blanked) {
        MEMORY_WRITE(16, VDP2_TVMD, MEMORY_READ(16, VDP2_TVMD) | TVMD_DISP);
        s_blanked = false;
    }
#endif
    s_stats.vin_vcnt = vcnt();
    s_v1_swap_due = (MEMORY_READ(16, VDP1_EDSR) & VDP1_EDSR_CEF) != 0u;
    s_stats.vblank_in++;
    if (s_commit_ready) {
        const uint16_t t0 = cpu_frt_count_get();
#ifndef SOR_GAME_ID
        s_vin_ticks = t0;
#endif
#if defined(SOR_GAME_ID) && SOR_GAME_ID == 1
        blank_long_commit();
#endif
        commit_staged();
        s_stats.commit_ticks = (uint16_t)(cpu_frt_count_get() - t0);
        s_commit_ready = false;
        if (!vdp2_tvmd_vblank_in()) {
            s_stats.queue_spill++;
        }
    }
}

void
sat_video_init(void)
{
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE, VDP2_TVMD_HORZ_NORMAL_A,
        VDP2_TVMD_VERT_224);
    vdp2_scrn_back_color_set(BACKDROP_ADDR, COLOR_RGB1555(1, 0, 0, 0));

    const vdp1_env_t env = {
        .bpp = VDP1_ENV_BPP_16,
        .rotation = VDP1_ENV_ROTATION_0,
        .color_mode = VDP1_ENV_COLOR_MODE_PALETTE,
        .sprite_type = 0,
        .erase_points = { { 0, 0 }, { SAT_VIDEO_WIDTH, SAT_VIDEO_HEIGHT } },
    };
    const int16_vec2_t clip = INT16_VEC2_INITIALIZER(SAT_VIDEO_WIDTH - 1, SAT_VIDEO_HEIGHT - 1);
    vdp1_env_set(&env);
    vdp1_sync_interval_set(0);
    vdp1_cmdt_system_clip_coord_set(&s_base[0]);
    vdp1_cmdt_param_vertex_set(&s_base[0], CMDT_VTX_SYSTEM_CLIP, &clip);
    vdp1_cmdt_local_coord_set(&s_base[1]);
    vdp1_cmdt_end_set(&s_base[2]);
    vdp1_sync_cmdt_put(s_base, 3, 0);

    s_queue_count = 0u;
    s_commit_ready = false;
    vdp_sync_vblank_in_set(sat_video_on_vblank_in, NULL);
    scu_ic_ihr_set(SCU_IC_INTERRUPT_SPRITE_END, on_v1_end);
    scu_ic_mask_chg(~SCU_IC_MASK_SPRITE_END, SCU_IC_MASK_NONE);
    vdp2_tvmd_display_set();
    if (!s_kept) s_text_regs = *vdp2_regs_get();
    s_kept = true;
}

bool
sat_video_queue(volatile void *dst, const void *src, size_t size)
{
    if (s_commit_ready || s_queue_count >= SAT_VIDEO_QUEUE) {
        s_stats.queue_full++;
        return false;
    }
    queue_entry_t *const e = &s_queue[s_queue_count];
    e->dst = (volatile uint16_t *)dst;
    e->src = (const uint16_t *)src;
    e->words = (uint32_t)(size / 2u);
    s_queue_count++;
    return true;
}

void
sat_video_backdrop(uint16_t rgb1555)
{
    s_backdrop = rgb1555;
    s_backdrop_ready = true;
}

void
sat_video_commit(const vdp1_cmdt_t *cmdts, uint16_t count)
{
#ifndef SOR_GAME_ID
    uint32_t waited = 0u;
#endif
    if (s_v1_at_commit) {
        /*
         * The last list's frame change comes first: a plot started before
         * it would draw over the buffer still to be shown, and a list put
         * while it plots would change it under the VDP1. Yaul changes
         * buffers at the VBlank-out after a VBlank-in that saw the plot
         * ended. A commit inside that VBlank waits for it (at most 39
         * lines). If the last plot had not ended at the VBlank-in, its
         * frame change is a frame away: this list is dropped, not waited
         * for, so the VDP2 state still goes out at the next VBlank (the
         * sprites stay a frame behind for this frame; v1_dropped).
         */
        if (cmdts != NULL && count != 0u) {
            if (!vdp1_sync_busy() || s_v1_swap_due) {
#ifndef SOR_GAME_ID
                const uint16_t w0 = cpu_frt_count_get();
#endif
                vdp1_sync_wait();
#ifndef SOR_GAME_ID
                waited = (uint16_t)(cpu_frt_count_get() - w0);
#endif
                uint16_t at = 0u;
                if (s_v1_bottom[s_v1_draw] >= V1_CLEAR_FIRST_ROW) {
                    v1_clear_put();
                    at = V1_CLEAR_CMDS;
                }
                s_v1_bottom[s_v1_draw] = v1_list_bottom(cmdts, count);
                s_v1_draw ^= 1u; /* the plot ends before its frame change */
                vdp1_sync_cmdt_put(cmdts, count, at);
                vdp1_sync_render(); /* PTMR 1: the plot starts now */
                vdp1_sync();
            } else {
                s_stats.v1_dropped++;
            }
        }
    } else {
        if (cmdts != NULL && count != 0u) {
            vdp1_sync_cmdt_put(cmdts, count, 0);
        }
        vdp1_sync_render();
        vdp1_sync();
    }
    if (s_text) {
        dbgio_flush(); /* queued for the same VBlank */
    }
    s_commit_ready = true;   /* written at the next VBlank-in, with the registers */
    vdp2_sync();
#ifdef SAT_VIDEO_WHILE_PLOTTING
    /* The game's work that no picture waits for: the list plots meanwhile, and the
     * VBlank handler shows this frame even if the work goes on past it. */
    extern void SAT_VIDEO_WHILE_PLOTTING(void);
    SAT_VIDEO_WHILE_PLOTTING();
#endif
#ifndef SOR_GAME_ID
    /* The VBlank handler reads the timer too, and a read inside another spoils it. */
    const uint32_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    const uint16_t t1 = cpu_frt_count_get();
    const bool early = s_commit_ready; /* the VBlank is still to come */
    cpu_intc_mask_set(mask);
#endif
    vdp2_sync_wait();
#ifndef SOR_GAME_ID
    /* The VBlank began `late` before s_vin_ticks. Yaul's handler ran in between,
     * which is work, not waiting. A line is 13.3 ticks. */
    const uint32_t late = s_stats.vin_vcnt > SAT_VIDEO_HEIGHT ? (s_stats.vin_vcnt - (uint32_t)SAT_VIDEO_HEIGHT) * 14u : 0u;
    const uint32_t idle = early ? (uint16_t)(s_vin_ticks - t1) : 0u;
    s_stats.wait_ticks = waited + (idle > late ? idle - late : 0u);
#endif
    s_stats.commits++;
}

bool
sat_video_vdp1_plotting(void)
{
    return vdp1_sync_busy() && (MEMORY_READ(16, VDP1_EDSR) & VDP1_EDSR_CEF) == 0u;
}

void
sat_video_vdp1_at_commit(void)
{
    vdp1_sync_interval_set(-1);
    v1_clear_build();
    s_v1_bottom[0] = SAT_VIDEO_HEIGHT; /* unknown: clear both once */
    s_v1_bottom[1] = SAT_VIDEO_HEIGHT;
    s_v1_draw = 0u;
    s_v1_at_commit = true;
}

void
sat_video_wait_vblank(void)
{
    vdp2_tvmd_vblank_in_next_wait(1);
}

const sat_video_stats_t *
sat_video_stats(void)
{
    return &s_stats;
}

void
sat_video_text_init(void)
{
    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    if (!s_text) s_text_regs = *vdp2_regs_get();
    s_text = true;
}

const vdp2_registers_t *
sat_video_first_regs(void)
{
    return &s_text_regs;
}

void
sat_video_text_again(void)
{
    sat_loading_cancel();
    *vdp2_regs_get() = s_text_regs;
    vdp2_scrn_display_clear();
    sat_video_init();
    sat_video_text_init();
}

void
sat_video_text_clear(void)
{
    dbgio_puts("\x1B[H\x1B[2J");
}

void
sat_video_text_puts(const char *s)
{
    dbgio_puts(s);
}

void
sat_video_text_printf(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    (void)vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    dbgio_puts(buf);
}

void
sat_video_plot_stop(void)
{
    vdp1_sync_wait();
    MEMORY_WRITE(16, VDP1_PTMR, 0u);      /* plot trigger off */
    scu_ic_mask_chg(SCU_IC_MASK_ALL, SCU_IC_MASK_SPRITE_END); /* the next executable has no handler here */
}

void
sat_video_mask(void)
{
    sat_video_plot_stop();
    vdp2_tvmd_display_clear();            /* the shadow too, so a sync keeps it off */
    MEMORY_WRITE(16, VDP2_TVMD, 0u);      /* display off now */
}

void
sat_video_unmask(void)
{
    vdp2_tvmd_display_set();
    vdp2_sync();
    vdp2_sync_wait();
}
