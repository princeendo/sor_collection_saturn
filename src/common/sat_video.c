#include "sat_video.h"

#include <stdarg.h>
#include <string.h>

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
static vdp1_cmdt_t s_base[3] __aligned(32);
static bool s_text;
static bool s_v1_at_commit; /* Yaul's variable interval: plot at the commit */
static bool s_v1_swap_due;  /* the plot had ended at the last VBlank-in: its frame change comes at the next VBlank-out */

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

static void
on_vblank_in(void *context)
{
    (void)context;
    s_stats.vin_vcnt = vcnt();
    s_v1_swap_due = (MEMORY_READ(16, VDP1_EDSR) & VDP1_EDSR_CEF) != 0u;
    s_stats.vblank_in++;
    if (s_commit_ready) {
        const uint16_t t0 = cpu_frt_count_get();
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
    vdp_sync_vblank_in_set(on_vblank_in, NULL);
    scu_ic_ihr_set(SCU_IC_INTERRUPT_SPRITE_END, on_v1_end);
    scu_ic_mask_chg(~SCU_IC_MASK_SPRITE_END, SCU_IC_MASK_NONE);
    vdp2_tvmd_display_set();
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
                vdp1_sync_wait();
                vdp1_sync_cmdt_put(cmdts, count, 0);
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
    vdp2_sync_wait();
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
    s_text = true;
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
sat_video_mask(void)
{
    vdp1_sync_wait();
    MEMORY_WRITE(16, VDP1_PTMR, 0u);      /* plot trigger off */
    scu_ic_mask_chg(SCU_IC_MASK_ALL, SCU_IC_MASK_SPRITE_END); /* the next executable has no handler here */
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
