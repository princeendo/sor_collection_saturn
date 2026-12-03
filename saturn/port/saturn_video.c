#include "saturn_video.h"

#include <yaul.h>
#include <string.h>
#ifdef PORT_RENDER_NATIVE
/*
 * RENDER=native (EXP-0098): the sprite table, line scroll table and VSRAM
 * come from the take hook's snapshots (sor2_render.c), not the guest VRAM.
 */
#include "sor2_render.h"
#ifdef PORT_SLAVE_SPRITES
#error "RENDER=native does not support the slave sprite modes yet"
#endif
#endif

/* BENCH_SAMPLE=1 counts samples taken while the display is waited for apart
 * (sampler.h, EXP-0035). */
#ifdef BENCH_SAMPLE
#include "sampler.h"
#define VIDEO_WAIT(stmt) SAMPLER_WAITING(stmt)
#else
#define VIDEO_WAIT(stmt) stmt
#endif

/* Rarely run code is compiled for size: High WRAM is short (EXP-0064). */
#define VIDEO_COLD __attribute__((noinline, optimize("Os")))

/* Benchmark builds count when the conversion ran against the beam (EXP-0064). */
#ifdef PORT_BENCH
#define VIDEO_STAT(stmt) do { stmt; } while (0)
saturn_video_stats_t saturn_video_stats;
#else
#define VIDEO_STAT(stmt) do { } while (0)
#endif

enum {
    SCREEN_WIDTH = 320,
    SCREEN_HEIGHT = 224,
    MAX_VDP1_SPRITE_CMDS = 512,
    MAX_MD_SAT = 80,
    /* Guest tiles a frame whose VDP2 copies wait for the VBlank (EXP-0064). */
    STAGE_TILES = 64,
    /* Map entry writes a frame that wait for the VBlank: room for a 768-byte
     * map DMA (384 entries, SoR2's area 0004/0002 every 8-13 frames) and the
     * HUD, which overflowed 192 into a whole-map rebuild of about 5,000
     * ticks (EXP-0100; 1,536 gained nothing more on air). */
    MAP_STAGE = 640,
};

/*
 * Each frame's conversion runs while the screen is drawn, so nothing it
 * writes may be what the VDPs are reading (EXP-0064):
 *
 * - Changed plane map entries, tile pixels for the VDP2, colors and the
 *   backdrop are queued and written at the VBlank after vdp2_sync, from
 *   saturn_video_vblank_in; Yaul commits the registers (scroll, map and
 *   line scroll table addresses) at that VBlank too.
 * - A change of plane layout rewrites the maps in full: that goes into the
 *   second map copy, which the registers select at the commit.
 * - A uniform horizontal scroll goes in the scroll registers with line
 *   scroll off; per-line or per-cell scroll goes into the line scroll table
 *   copy not shown, selected at the commit.
 * - The VDP1 redraws its command table every field (vdp1_sync_interval 0),
 *   so its tile store also has two copies: the conversion writes the one
 *   the current table does not use, and the new table points at it.
 *
 * Bank A0 (128 KiB): NBG0 and NBG2 64x64 maps and the NBG0 H-line scroll
 * table, copy 0 at 0x00000/0x04000/0x08000, copy 1 at 0x10000/0x14000/0x08400.
 * Bank A1: the same for NBG1, NBG3 and the NBG1 H-line scroll table.
 *
 * Low WRAM from SHADOW_ADDR mirrors the guest VRAM's map ranges as last
 * converted, so that only map entries that changed are converted
 * (saturn_video.h).
 */
#define SHADOW_ADDR SATURN_VIDEO_SHADOW_ADDR
#define A0_ADDR(off) VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A0, (off))
#define A1_ADDR(off) VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A1, (off))

typedef struct {
    vdp2_vram_t nbg0, nbg1, nbg2, nbg3, ls0, ls1;
} plane_addrs_t;

static const plane_addrs_t k_planes[2] = {
    { A0_ADDR(0x00000UL), A1_ADDR(0x00000UL), A0_ADDR(0x04000UL), A1_ADDR(0x04000UL),
        A0_ADDR(0x08000UL), A1_ADDR(0x08000UL) },
    { A0_ADDR(0x10000UL), A1_ADDR(0x10000UL), A0_ADDR(0x14000UL), A1_ADDR(0x14000UL),
        A0_ADDR(0x08400UL), A1_ADDR(0x08400UL) },
};

/* Bank B0 (128 KiB): 2048 tiles (64 KiB) + 1 blank tile for NBG0 & NBG2 */
#define B0_CHARS_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B0, 0x00000UL)
#define B0_BLANK_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B0, 0x10000UL)

/* Bank B1 (128 KiB): 2048 tiles (64 KiB) + 1 blank tile + backdrop color */
#define B1_CHARS_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x00000UL)
#define B1_BLANK_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x10000UL)
#define BACKDROP_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL)

/* VDP1 VRAM: two 64 KiB tile character stores (2048 * 32 B each). */
#define VDP1_CHARS_BASE(store) ((store) != 0u ? 0x20000UL : 0x10000UL)
/* The stores' difference in a command's character address (8-byte units). */
#define VDP1_SRCA_STEP ((uint16_t)(0x10000UL >> 3))
/* EDSR CEF: the VDP1 has finished drawing the current field's table. */
#define VDP1_EDSR_CEF 0x0002u

static vdp1_cmdt_t s_cmdts[MAX_VDP1_SPRITE_CMDS + 3] __aligned(32);
#ifdef PORT_SLAVE_SPRITES
/*
 * EXP-0081. In mode C the slave writes s_cmdts, so the master reads it
 * through the cache-through address (retargeting, digests): a line it read
 * earlier may otherwise be stale. The slave purges its own cache when a job
 * starts, so it reads what the master wrote. Both CPUs write through their
 * caches (the SH-2 cache is write-through), and the SCU DMA reads memory.
 */
#define SV_CT(p) ((__typeof__(p))((uintptr_t)(p) | 0x20000000UL))
static vdp1_cmdt_t *s_cmdts_rd = s_cmdts;
static uint8_t s_slave_mode = SV_SLAVE_A;
/*
 * The job mailbox, one cache line, accessed by both CPUs only through the
 * cache-through address. The master writes the descriptor, then req_gen;
 * the slave writes the result, then done_gen. One job is outstanding at a
 * time: the master publishes after upload_tiles has chosen the tile store
 * and the stale decision is made, and waits for done_gen == req_gen before
 * it reads the count or hands s_cmdts to the VDP1. s_cmdts is the slave's
 * from publication to completion; it is reusable once the SCU DMA started
 * by the previous hand-over has finished (counted in dma_busy).
 */
typedef struct {
    uint32_t req_gen;          /* master */
    const md_vdp_t *vdp;       /* master */
    uint32_t chars_base;       /* master */
    uint32_t delay;            /* master: verification delay, slave FRT ticks */
    uint32_t done_gen;         /* slave */
    uint32_t cmd_count;        /* slave */
    uint32_t ticks;            /* slave: its FRT/128 ticks for the job */
    uint32_t jobs;             /* slave: jobs completed */
} sv_job_t;
_Static_assert(sizeof(sv_job_t) == 32u, "one cache line");
static sv_job_t s_job __aligned(32);
static uint32_t s_slave_sig __aligned(16);
#define SV_JOB ((volatile sv_job_t *)SV_CT(&s_job))
#define SV_SIG (*(volatile uint32_t *)SV_CT(&s_slave_sig))
static uint32_t s_job_gen;
saturn_video_slave_stats_t saturn_video_slave_stats;
uint16_t saturn_video_last_build;
uint16_t saturn_video_last_wait;
#ifdef BENCH_VERIFY
static uint16_t s_v1seq_cmds;
#endif
#else
#define s_cmdts_rd s_cmdts
#endif
volatile uint16_t saturn_video_convert_end_frt;
volatile uint16_t saturn_video_convert_start_frt;
#ifndef PORT_RENDER_NATIVE
static uint8_t s_sat_order[MAX_MD_SAT];
#endif
static uint8_t s_prev_reg[24];
static bool s_force_full_sync;
static bool s_display_on;
/* Commands in s_cmdts while it matches the sprite table; 0 when stale. */
static uint16_t s_sprite_cmds;
/* Commands given to the VDP1 by the last sync. */
static uint16_t s_last_cmds;

/* Guest VRAM chunks written since the planes were last converted. */
static uint32_t s_map_dirty[64];
static bool s_has_map_dirty;
static bool s_nbg3_cleared;
static bool s_nbg3_has_win;
/* The map copy the registers select once the pending commit is made. */
static uint8_t s_plane_front;
/* NBG0/NBG1 horizontal scroll: line scroll table copy, or uniform values. */
static bool s_ls_on;
static uint8_t s_ls_front;
static uint16_t s_ls_sx_a;
static uint16_t s_ls_sx_b;
#ifdef PORT_RENDER_NATIVE
/* Column scroll through the vertical cell scroll table (EXP-0099). */
static bool s_vcs_on;
static uint8_t s_vcs_front;
#endif
/* Map entry writes queued for the shown copy (saturn_video_vblank_in). */
static uint16_t s_map_count;
static bool s_map_overflow;

/* VDP1 tile stores: the newest, the one s_cmdts points at, and the tiles
 * each store lacks. */
static uint8_t s_v1_store;
static uint8_t s_list_store;
static uint32_t s_v1_pending[2][64];
/* s_vblank_in when the last command table was handed to the VDP1. */
static uint32_t s_v1_put_vblank;
static volatile uint32_t s_vblank_in;

static const uint32_t k_bit32[32];

/*
 * What the next VBlank writes (saturn_video_vblank_in). The queues stay in
 * High WRAM: in Low WRAM they cost 5-17 conversion ticks a frame more in
 * Mednafen (EXP-0064).
 */
static uint32_t s_stage_px[STAGE_TILES][8];
static volatile uint32_t *s_map_dst[MAP_STAGE];
static uint32_t s_map_val[MAP_STAGE];
static uint16_t s_stage_tile[STAGE_TILES];
static uint16_t s_stage_count;
/* Tiles of the last commit, still in the queue's buffer until the next. */
static uint16_t s_prev_stage_count;
static uint16_t s_cram[64] __aligned(4); /* converted colors, also the digest's */
static uint16_t s_md_cram[64];            /* the guest colors s_cram holds */
static uint16_t s_back_color;
static bool s_stage_cram;
static bool s_stage_back;
static volatile bool s_commit_ready;

/* 3-bit Genesis channel (0..7) mapped to 5-bit Saturn RGB1555 (0..31). */
static const uint8_t k_3to5[8] = { 0u, 4u, 9u, 13u, 18u, 22u, 27u, 31u };

static color_rgb1555_t
md_cram_to_rgb1555(uint16_t cram_word)
{
    uint8_t r = k_3to5[(cram_word >> 1) & 0x07u];
    uint8_t g = k_3to5[(cram_word >> 5) & 0x07u];
    uint8_t b = k_3to5[(cram_word >> 9) & 0x07u];
    return COLOR_RGB1555(1, r, g, b);
}

static uint16_t
plane_cells(uint8_t code)
{
    switch (code & 0x03u) {
    case 0x01u:
        return 64u;
    case 0x03u:
        return 128u;
    default:
        return 32u;
    }
}

#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && \
    (defined(__GNUC__) || defined(__clang__))
typedef uint16_t __attribute__((__may_alias__)) sv_u16_alias_t;
#endif

static inline uint16_t
read_vram_word(const md_vdp_t *vdp, uint16_t addr)
{
    uint16_t even = addr & 0xFFFEu;
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && \
    (defined(__GNUC__) || defined(__clang__))
    return *(const sv_u16_alias_t *)(const void *)(vdp->vram + even);
#else
    return (uint16_t)(((uint16_t)vdp->vram[even] << 8) | vdp->vram[even + 1u]);
#endif
}

/*
 * A Mega Drive name table entry's V and H flips (bits 12 and 11) go to the
 * PND's bits 31 and 30 by one unsigned shift: passed as two bools to the
 * SDK's macro, GCC built them with arithmetic shifts, a libgcc call one bit
 * at a time on the SH-2 (EXP-0095).
 */
/* Sprite table word k (0-3) of entry i, and line scroll word at byte off. */
static inline uint16_t
sat_word(const md_vdp_t *vdp, uint16_t satb, uint16_t i, unsigned k)
{
#ifdef PORT_RENDER_NATIVE
    (void)vdp;
    (void)satb;
    return sor2_render.sat[i * 4u + k];
#else
    return k < 2u ? vdp->sat[i * 4u + k]
                  : read_vram_word(vdp, (uint16_t)(satb + i * 8u + k * 2u));
#endif
}

static inline uint16_t
hs_word(const md_vdp_t *vdp, uint16_t hscb, uint16_t off)
{
#ifdef PORT_RENDER_NATIVE
    (void)vdp;
    (void)hscb;
    return sor2_render.hscroll[(off >> 1) & 511u];
#else
    return read_vram_word(vdp, (uint16_t)(hscb + off));
#endif
}

static inline uint16_t
vs_word(const md_vdp_t *vdp, unsigned i)
{
#ifdef PORT_RENDER_NATIVE
    (void)vdp;
    return sor2_render.vsram[i];
#else
    return vdp->vsram[i];
#endif
}

static uint32_t
pnd_2word(uint32_t char_addr, uint8_t pal, uint16_t entry)
{
    return VDP2_SCRN_PND_CONFIG_8(0,
        char_addr,
        VDP2_CRAM_MODE_0_OFFSET(0, pal, 0),
        0u,
        0u,
        0u,
        0u) | ((uint32_t)(entry & 0x1800u) << 19);
}

/*
 * Plane B's priority bit as the special priority bit of its NBG1 entry:
 * NBG1 takes its priority number's lowest bit from it (per-character mode,
 * reset_state), so high-priority plane B cells draw above plane A's
 * low-priority cells and the low-priority sprites (EXP-0083).
 */
static inline uint32_t
plane_b_priority(uint16_t entry)
{
    return (uint32_t)(entry & 0x8000u) << 14; /* bit 15 to the PND's bit 29 */
}

static VIDEO_COLD void
configure_nbg_plane(vdp2_scrn_t screen, vdp2_vram_t map_addr, vdp2_vram_t cp_addr)
{
    const vdp2_scrn_cell_format_t format = {
        .scroll_screen = screen,
        .cc_count = VDP2_SCRN_CCC_PALETTE_16,
        .character_size = 1,
        .pnd_size = 2,
        .auxiliary_mode = 0,
        .plane_size = 1,
        .cp_table = cp_addr,
        .color_palette = VDP2_CRAM_MODE_0_OFFSET(0, 0, 0),
        .map_bases.plane_a = map_addr,
        .map_bases.plane_b = map_addr,
        .map_bases.plane_c = map_addr,
        .map_bases.plane_d = map_addr,
    };
    vdp2_scrn_cell_format_set(&format);
}

/* Point the map registers at one copy, through the SDK. */
static VIDEO_COLD void
configure_map_copy(unsigned copy)
{
    const plane_addrs_t *const a = &k_planes[copy];
    configure_nbg_plane(VDP2_SCRN_NBG0, a->nbg0, B0_CHARS_ADDR);
    configure_nbg_plane(VDP2_SCRN_NBG1, a->nbg1, B1_CHARS_ADDR);
    configure_nbg_plane(VDP2_SCRN_NBG2, a->nbg2, B0_CHARS_ADDR);
    configure_nbg_plane(VDP2_SCRN_NBG3, a->nbg3, B1_CHARS_ADDR);
}

/* Point the line scroll registers at one table copy, through the SDK. */
static VIDEO_COLD void
configure_line_scroll(unsigned copy, bool on)
{
    const vdp2_scrn_ls_format_t ls0 = {
        .scroll_screen = VDP2_SCRN_NBG0,
        .table = k_planes[copy].ls0,
        .interval = 0,
        .enable = on ? VDP2_SCRN_LS_HORZ : 0,
    };
    const vdp2_scrn_ls_format_t ls1 = {
        .scroll_screen = VDP2_SCRN_NBG1,
        .table = k_planes[copy].ls1,
        .interval = 0,
        .enable = on ? VDP2_SCRN_LS_HORZ : 0,
    };
    vdp2_scrn_ls_set(&ls0);
    vdp2_scrn_ls_set(&ls1);
}

/*
 * The registers each copy needs, as the SDK sets them (map offset and map
 * registers; line scroll control and table addresses): switching copies
 * stores these words in the SDK's register buffer, committed by the next
 * vdp2_sync, instead of recomputing the screens' formats every frame.
 */
enum { MAP_REGS = 9, LS_REGS = 5 };
static uint16_t s_map_regs[2][MAP_REGS];
static uint16_t s_ls_regs[2][2][LS_REGS]; /* [copy][on] */

static VIDEO_COLD void
map_regs_access(uint16_t *regs, bool store)
{
    vdp2_registers_t *const r = vdp2_regs_get();
    volatile uint16_t *const fields[MAP_REGS] = {
        &r->mpofn, &r->mpabn0, &r->mpcdn0, &r->mpabn1, &r->mpcdn1, &r->mpabn2, &r->mpcdn2,
        &r->mpabn3, &r->mpcdn3,
    };
    for (unsigned i = 0u; i < MAP_REGS; i++) {
        if (store) {
            *fields[i] = regs[i];
        } else {
            regs[i] = *fields[i];
        }
    }
}

static VIDEO_COLD void
ls_regs_access(uint16_t *regs, bool store)
{
    vdp2_registers_t *const r = vdp2_regs_get();
    volatile uint16_t *const fields[LS_REGS] = {
        &r->scrctl, &r->lsta0u, &r->lsta0l, &r->lsta1u, &r->lsta1l,
    };
    for (unsigned i = 0u; i < LS_REGS; i++) {
        if (store) {
            *fields[i] = regs[i];
        } else {
            regs[i] = *fields[i];
        }
    }
}

static void
select_map_copy(unsigned copy)
{
    map_regs_access(s_map_regs[copy], true);
}

static void
select_line_scroll(unsigned copy, bool on)
{
    ls_regs_access(s_ls_regs[copy][on ? 1u : 0u], true);
}

/* Conversion state as saturn_video_init leaves it: everything converted
 * anew at the next present, copy 0 shown, nothing queued. */
static VIDEO_COLD void
reset_state(void)
{
    memset(s_prev_reg, 0, sizeof(s_prev_reg));
    memset(s_map_dirty, 0, sizeof(s_map_dirty));
    s_has_map_dirty = false;
    s_nbg3_cleared = false;
    s_nbg3_has_win = false;
    s_plane_front = 0u;
    s_ls_on = false;
    s_ls_front = 0u;
    s_ls_sx_a = 0u;
    s_ls_sx_b = 0u;
    s_map_count = 0u;
    s_map_overflow = false;
    s_force_full_sync = true;
    s_display_on = false;
    s_sprite_cmds = 0u;
    s_last_cmds = 0u;
    s_v1_store = 0u;
    s_list_store = 0u;
    memset(s_v1_pending, 0, sizeof(s_v1_pending));
    s_v1_put_vblank = s_vblank_in - 1u;
    s_stage_count = 0u;
    s_prev_stage_count = 0u;
    s_stage_cram = false;
    s_stage_back = false;
    s_commit_ready = false;
    memset(s_cram, 0, sizeof(s_cram));
    memset(s_md_cram, 0xFF, sizeof(s_md_cram)); /* no guest color: all converted */
    for (unsigned copy = 0u; copy < 2u; copy++) {
        configure_map_copy(copy);
        map_regs_access(s_map_regs[copy], false);
        for (unsigned on = 0u; on < 2u; on++) {
            configure_line_scroll(copy, on != 0u);
            ls_regs_access(s_ls_regs[copy][on], false);
        }
    }
    select_map_copy(0u);
    select_line_scroll(0u, false);
#ifdef PORT_RENDER_NATIVE
    s_vcs_on = false;
    s_vcs_front = 0u;
#endif
    /* NBG1: priority per character (SFPRMD N1SPRM = 1), see plane_b_priority. */
    vdp2_regs_get()->sfprmd = 0x0004u;
}

VIDEO_COLD void
saturn_video_init(void)
{
    const vdp2_vram_ctl_t vram_ctl = {
        .coefficient_table = VDP2_VRAM_CTL_COEFFICIENT_TABLE_VRAM,
        .vram_mode = VDP2_VRAM_CTL_MODE_PART_BANK_BOTH,
    };
    const vdp2_vram_cycp_t cycp = {
        .pt = {
            /* A0: NBG0 (T0..T1) and NBG2 (T2..T3) 2-word PND reads; under
             * RENDER=native the vertical cell scroll table (T4..T5, EXP-0099) */
            {
                .t0 = VDP2_VRAM_CYCP_PNDR_NBG0,
                .t1 = VDP2_VRAM_CYCP_PNDR_NBG0,
                .t2 = VDP2_VRAM_CYCP_PNDR_NBG2,
                .t3 = VDP2_VRAM_CYCP_PNDR_NBG2,
#ifdef PORT_RENDER_NATIVE
                .t4 = VDP2_VRAM_CYCP_VCSTDR_NBG0,
                .t5 = VDP2_VRAM_CYCP_VCSTDR_NBG1,
#else
                .t4 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t5 = VDP2_VRAM_CYCP_NO_ACCESS,
#endif
                .t6 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t7 = VDP2_VRAM_CYCP_CPU_RW,
            },
            /* A1: NBG1 (T0..T1) and NBG3 (T2..T3) 2-word PND reads */
            {
                .t0 = VDP2_VRAM_CYCP_PNDR_NBG1,
                .t1 = VDP2_VRAM_CYCP_PNDR_NBG1,
                .t2 = VDP2_VRAM_CYCP_PNDR_NBG3,
                .t3 = VDP2_VRAM_CYCP_PNDR_NBG3,
                .t4 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t5 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t6 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t7 = VDP2_VRAM_CYCP_CPU_RW,
            },
            /* B0: NBG0 (T4) and NBG2 (T6) character pattern reads */
            {
                .t0 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t1 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t2 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t3 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t4 = VDP2_VRAM_CYCP_CHPNDR_NBG0,
                .t5 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t6 = VDP2_VRAM_CYCP_CHPNDR_NBG2,
                .t7 = VDP2_VRAM_CYCP_CPU_RW,
            },
            /* B1: NBG1 (T4) and NBG3 (T6) character pattern reads */
            {
                .t0 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t1 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t2 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t3 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t4 = VDP2_VRAM_CYCP_CHPNDR_NBG1,
                .t5 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t6 = VDP2_VRAM_CYCP_CHPNDR_NBG3,
                .t7 = VDP2_VRAM_CYCP_CPU_RW,
            },
        },
    };

    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
        VDP2_TVMD_HORZ_NORMAL_A, VDP2_TVMD_VERT_224);

    vdp2_vram_control_set(&vram_ctl);
    vdp2_vram_cycp_set(&cycp);
    vdp2_cram_mode_set(0);

    /* Zero out VDP2 tile & blank regions and both VDP1 stores before
     * enabling screens. */
    memset((void *)B0_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)B1_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)VDP1_VRAM(VDP1_CHARS_BASE(0u)), 0, 0x10000UL);
    memset((void *)VDP1_VRAM(VDP1_CHARS_BASE(1u)), 0, 0x10000UL);

    /*
     * The Mega Drive order, back to front: plane B low, plane A low, sprites
     * low, plane B high, plane A high, sprites high (EXP-0083). Plane B low
     * and high are NBG1 at 2 and 3 (its lowest bit per character); at equal
     * priority the VDP2 draws sprites over NBG0 over NBG1, so plane A low and
     * the low sprites share 2.
     */
    vdp2_scrn_priority_set(VDP2_SCRN_NBG1, 2);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG0, 2);
    vdp2_sprite_priority_set(0, 2);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG2, 5);
    vdp2_sprite_priority_set(1, 6);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG3, 7);

    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG0, FIX16(0));
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG1, FIX16(0));
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG3, FIX16(0));
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG3, FIX16(0));
    vdp2_scrn_back_color_set(BACKDROP_ADDR, COLOR_RGB1555(1, 0, 0, 0));

    const vdp1_env_t env = {
        .bpp = VDP1_ENV_BPP_16,
        .rotation = VDP1_ENV_ROTATION_0,
        .color_mode = VDP1_ENV_COLOR_MODE_PALETTE,
        .sprite_type = 0,
        .erase_points = { { 0, 0 }, { SCREEN_WIDTH, SCREEN_HEIGHT } },
    };
    const int16_vec2_t clip = INT16_VEC2_INITIALIZER(SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    vdp1_env_set(&env);
    vdp1_sync_interval_set(0);

    vdp1_cmdt_system_clip_coord_set(&s_cmdts[0]);
    vdp1_cmdt_param_vertex_set(&s_cmdts[0], CMDT_VTX_SYSTEM_CLIP, &clip);
    vdp1_cmdt_local_coord_set(&s_cmdts[1]);
    vdp1_cmdt_end_set(&s_cmdts[2]);

    reset_state();
    vdp2_scrn_display_clear();
    vdp2_tvmd_display_set();
}

#ifdef BENCH_CCR_MATRIX
VIDEO_COLD void
saturn_video_reset(void)
{
    vdp1_sync_wait();
    memset((void *)B0_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)B1_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)VDP1_VRAM(VDP1_CHARS_BASE(0u)), 0, 0x10000UL);
    memset((void *)VDP1_VRAM(VDP1_CHARS_BASE(1u)), 0, 0x10000UL);
    reset_state();
    vdp2_scrn_display_clear();
}
#endif

/* Write what the last present queued. Called in the VBlank, or with
 * interrupts masked. */
static void
commit_staged(void)
{
    if (s_stage_cram) {
        volatile uint32_t *const cram_dst = (volatile uint32_t *)VDP2_CRAM_ADDR(0);
        const uint32_t *const src = (const uint32_t *)(const void *)s_cram;
        for (uint32_t i = 0u; i < 32u; i++) {
            cram_dst[i] = src[i];
        }
        s_stage_cram = false;
    }
    if (s_stage_back) {
        *(volatile uint16_t *)BACKDROP_ADDR = s_back_color;
        s_stage_back = false;
    }
    for (uint32_t n = 0u; n < s_map_count; n++) {
        *s_map_dst[n] = s_map_val[n];
    }
    s_map_count = 0u;
    for (uint32_t n = 0u; n < s_stage_count; n++) {
        const uint32_t byte_off = (uint32_t)s_stage_tile[n] << 5;
        volatile uint32_t *const b0 = (volatile uint32_t *)(B0_CHARS_ADDR + byte_off);
        volatile uint32_t *const b1 = (volatile uint32_t *)(B1_CHARS_ADDR + byte_off);
        const uint32_t *const px = s_stage_px[n];
        for (uint32_t w = 0u; w < 8u; w++) {
            const uint32_t v = px[w];
            b0[w] = v;
            b1[w] = v;
        }
    }
    s_prev_stage_count = s_stage_count;
    s_stage_count = 0u;
}

void
saturn_video_vblank_in(void)
{
    s_vblank_in++;
    if (s_commit_ready) {
        commit_staged();
        s_commit_ready = false;
        /* Still in the VBlank once written? */
        VIDEO_STAT(if (!vdp2_tvmd_vblank_in()) saturn_video_stats.commit_spill++);
    }
}

static void
stage_back_color(color_rgb1555_t color)
{
    s_back_color = color.raw;
    s_stage_back = true;
}

/* The guest colors: the renderer's copy under RENDER=native (EXP-0099). */
#ifdef PORT_RENDER_NATIVE
#define GUEST_CRAM(vdp) ((void)(vdp), sor2_render.cram)
#define CRAM_PENDING(vdp) \
    ((void)(vdp), (sor2_render.cram_changed[0] | sor2_render.cram_changed[1]) != 0u)
#else
#define GUEST_CRAM(vdp) ((vdp)->cram)
#define CRAM_PENDING(vdp) ((vdp)->cram_dirty)
#endif

static void
convert_cram(md_vdp_t *vdp)
{
    const uint16_t *const cram = GUEST_CRAM(vdp);
    /* Only the colors that changed: fades and flashes change a few. */
    for (uint32_t i = 0u; i < 64u; i++) {
        const uint16_t c = cram[i];
        if (c != s_md_cram[i]) {
            s_md_cram[i] = c;
            s_cram[i] = md_cram_to_rgb1555(c).raw;
            s_stage_cram = true;
        }
    }
    if (vdp->reg[1] & 0x40u) {
        const uint8_t bg_idx = vdp->reg[7] & 0x3Fu;
        stage_back_color(md_cram_to_rgb1555(cram[bg_idx]));
    }
    vdp->cram_dirty = false;
#ifdef PORT_RENDER_NATIVE
    sor2_render.cram_changed[0] = 0u;
    sor2_render.cram_changed[1] = 0u;
#endif
}

/*
 * Upload the guest tiles written since the last present (EXP-0064):
 * - each into the VDP1 store the current command table does not use, with
 *   the tiles that store still lacks from earlier frames; that store becomes
 *   the newest and the next table points at it;
 * - their VDP2 copies into the queue for the VBlank (written at once when
 *   the queue is full);
 * - marked for the planes.
 * The store written was in the table handed over before the last one, so a
 * draw that started before the last hand-over may still read it: wait
 * until a VBlank has passed since that hand-over or the VDP1 has finished
 * its field.
 */
static void
upload_tiles(md_vdp_t *vdp)
{
    uint32_t any = 0u;
    for (uint32_t word_idx = 0u; word_idx < 64u; word_idx++) {
        any |= vdp->dirty_tiles[word_idx];
    }
    if (any == 0u) {
        return;
    }
    if (s_vblank_in == s_v1_put_vblank &&
        (MEMORY_READ(16, VDP1(EDSR)) & VDP1_EDSR_CEF) == 0u) {
        VIDEO_STAT(saturn_video_stats.v1_waits++);
        while (s_vblank_in == s_v1_put_vblank &&
            (MEMORY_READ(16, VDP1(EDSR)) & VDP1_EDSR_CEF) == 0u) {
        }
    }
    const unsigned store = s_v1_store ^ 1u;
    const uint32_t v1_base = VDP1_CHARS_BASE(store);
    uint32_t *const lacks = s_v1_pending[store];
    uint32_t *const lacks_other = s_v1_pending[store ^ 1u];
    /*
     * Tiles the store lacks from the last presented frame are still in the
     * queue's buffer: take them from High WRAM rather than the guest VRAM
     * in Low WRAM, unless they changed again since.
     */
    for (uint32_t i = 0u; i < s_prev_stage_count; i++) {
        const uint32_t tile_idx = s_stage_tile[i];
        const uint32_t word_idx = tile_idx >> 5;
        const uint32_t bit = k_bit32[tile_idx & 31u];
        if ((lacks[word_idx] & bit) == 0u || (vdp->dirty_tiles[word_idx] & bit) != 0u) {
            continue;
        }
        lacks[word_idx] &= ~bit;
        const uint32_t *const px = s_stage_px[i];
        volatile uint32_t *const v1 = (volatile uint32_t *)VDP1_VRAM(v1_base + (tile_idx << 5));
        for (uint32_t w = 0u; w < 8u; w++) {
            v1[w] = px[w];
        }
    }
    s_prev_stage_count = 0u;
    uint32_t n = s_stage_count;
    for (uint32_t word_idx = 0u; word_idx < 64u; word_idx++) {
        uint32_t mask = vdp->dirty_tiles[word_idx];
        if (mask != 0u) {
            vdp->dirty_tiles[word_idx] = 0u;
            s_map_dirty[word_idx] |= mask;
            s_has_map_dirty = true;
            lacks_other[word_idx] |= mask;
            lacks[word_idx] &= ~mask;
            for (uint32_t bit = 0u; mask != 0u; bit++, mask >>= 1) {
                if ((mask & 1u) == 0u) {
                    continue;
                }
                const uint32_t tile_idx = (word_idx << 5) | bit;
                const uint32_t byte_off = tile_idx << 5;
                const uint32_t *const src = (const uint32_t *)(const void *)(vdp->vram + byte_off);
                volatile uint32_t *const v1 = (volatile uint32_t *)VDP1_VRAM(v1_base + byte_off);
                if (n < STAGE_TILES) {
                    uint32_t *const px = s_stage_px[n];
                    s_stage_tile[n] = (uint16_t)tile_idx;
                    n++;
                    for (uint32_t w = 0u; w < 8u; w++) {
                        const uint32_t v = src[w];
                        px[w] = v;
                        v1[w] = v;
                    }
                    continue;
                }
                VIDEO_STAT(saturn_video_stats.stage_over++);
                volatile uint32_t *const b0 = (volatile uint32_t *)(B0_CHARS_ADDR + byte_off);
                volatile uint32_t *const b1 = (volatile uint32_t *)(B1_CHARS_ADDR + byte_off);
                for (uint32_t w = 0u; w < 8u; w++) {
                    const uint32_t v = src[w];
                    v1[w] = v;
                    b0[w] = v;
                    b1[w] = v;
                }
            }
        }
        uint32_t rest = lacks[word_idx];
        if (rest == 0u) {
            continue;
        }
        lacks[word_idx] = 0u;
        for (uint32_t bit = 0u; rest != 0u; bit++, rest >>= 1) {
            if ((rest & 1u) == 0u) {
                continue;
            }
            const uint32_t byte_off = ((word_idx << 5) | bit) << 5;
            const uint32_t *const src = (const uint32_t *)(const void *)(vdp->vram + byte_off);
            volatile uint32_t *const v1 = (volatile uint32_t *)VDP1_VRAM(v1_base + byte_off);
            for (uint32_t w = 0u; w < 8u; w++) {
                v1[w] = src[w];
            }
        }
    }
    VIDEO_STAT(saturn_video_stats.staged += n - s_stage_count);
    s_stage_count = (uint16_t)n;
    s_v1_store = (uint8_t)store;
}

/*
 * Bit masks by number: the SH-2 has no variable shift, so `1u << n` is a
 * library call (EXP-0025). k_low_mask[n] has the n lowest bits set.
 */
static const uint32_t k_bit32[32] = {
    0x00000001u, 0x00000002u, 0x00000004u, 0x00000008u,
    0x00000010u, 0x00000020u, 0x00000040u, 0x00000080u,
    0x00000100u, 0x00000200u, 0x00000400u, 0x00000800u,
    0x00001000u, 0x00002000u, 0x00004000u, 0x00008000u,
    0x00010000u, 0x00020000u, 0x00040000u, 0x00080000u,
    0x00100000u, 0x00200000u, 0x00400000u, 0x00800000u,
    0x01000000u, 0x02000000u, 0x04000000u, 0x08000000u,
    0x10000000u, 0x20000000u, 0x40000000u, 0x80000000u,
};
static const uint32_t k_low_mask[33] = {
    0x00000000u,
    0x00000001u, 0x00000003u, 0x00000007u, 0x0000000Fu,
    0x0000001Fu, 0x0000003Fu, 0x0000007Fu, 0x000000FFu,
    0x000001FFu, 0x000003FFu, 0x000007FFu, 0x00000FFFu,
    0x00001FFFu, 0x00003FFFu, 0x00007FFFu, 0x0000FFFFu,
    0x0001FFFFu, 0x0003FFFFu, 0x0007FFFFu, 0x000FFFFFu,
    0x001FFFFFu, 0x003FFFFFu, 0x007FFFFFu, 0x00FFFFFFu,
    0x01FFFFFFu, 0x03FFFFFFu, 0x07FFFFFFu, 0x0FFFFFFFu,
    0x1FFFFFFFu, 0x3FFFFFFFu, 0x7FFFFFFFu, 0xFFFFFFFFu,
};

static inline bool
tile_dirty(const uint32_t dirty[64], uint32_t tile)
{
    return (dirty[tile >> 5] & k_bit32[tile & 31u]) != 0u;
}

/* Whether any 32-byte unit touched by [base, base + byte_len) is dirty. */
static bool
range_dirty(const uint32_t dirty[64], uint16_t base, uint16_t byte_len)
{
    if (byte_len == 0u) {
        return false;
    }
    uint32_t tile = (uint32_t)base >> 5;
    uint32_t left = ((uint32_t)(base & 31u) + (uint32_t)byte_len + 31u) >> 5;
    while (left != 0u) {
        tile &= 2047u;
        const uint32_t bit = tile & 31u;
        const uint32_t count = (left < 32u - bit) ? left : 32u - bit;
        if ((dirty[tile >> 5] & (k_low_mask[bit + count] & ~k_low_mask[bit])) != 0u) {
            return true;
        }
        tile += count;
        left -= count;
    }
    return false;
}

static void
plane_size(const md_vdp_t *vdp, uint16_t *plane_w, uint16_t *plane_h)
{
    uint16_t w = plane_cells(vdp->reg[16]);
    uint16_t h = plane_cells((uint8_t)(vdp->reg[16] >> 4));
    if (w == 128u && h > 32u) {
        h = 32u;
    } else if (w == 64u && h == 128u) {
        h = 64u;
    }
    *plane_w = w;
    *plane_h = h;
}

/*
 * Queue one map entry write for the VBlank; when the queue is full, note it
 * (sync_planes then converts the maps in full).
 */
static inline void
put_map(volatile uint32_t *dst, uint32_t value)
{
    const uint32_t n = s_map_count;
    if (n < MAP_STAGE) {
        s_map_dst[n] = dst;
        s_map_val[n] = value;
        s_map_count = (uint16_t)(n + 1u);
        return;
    }
    s_map_overflow = true;
    (void)dst;
    (void)value;
}

/* Queue one plane A or B entry for every Saturn map cell it covers (EXP-0022). */
static inline void
put_plane_entry(const md_vdp_t *vdp, const plane_addrs_t *a, bool plane_a, uint16_t base,
    uint16_t md_index, uint16_t plane_w, uint16_t plane_h, uint32_t blank)
{
    /* plane_w is 32, 64 or 128 cells: split the index without a division. */
    uint16_t md_cy;
    if (plane_w == 32u) {
        md_cy = (uint16_t)(md_index >> 5);
    } else if (plane_w == 64u) {
        md_cy = (uint16_t)(md_index >> 6);
    } else {
        md_cy = (uint16_t)(md_index >> 7);
    }
    const uint16_t md_cx = (uint16_t)(md_index & (uint16_t)(plane_w - 1u));
    if (md_cx >= 64u || md_cy >= plane_h) {
        return;
    }
    const uint16_t entry = read_vram_word(vdp, (uint16_t)(base + (md_index << 1)));
    const uint32_t pnd = pnd_2word(
        (plane_a ? B0_CHARS_ADDR : B1_CHARS_ADDR) + ((uint32_t)(entry & 0x07FFu) << 5),
        (uint8_t)((entry >> 13) & 0x03u),
        entry);
    volatile uint32_t *const nbg0 = (volatile uint32_t *)a->nbg0;
    volatile uint32_t *const nbg1 = (volatile uint32_t *)a->nbg1;
    volatile uint32_t *const nbg2 = (volatile uint32_t *)a->nbg2;
    for (uint16_t cy = md_cy; cy < 64u; cy = (uint16_t)(cy + plane_h)) {
        for (uint16_t cx = md_cx; cx < 64u; cx = (uint16_t)(cx + plane_w)) {
            const uint16_t idx = (uint16_t)((cy << 6) | cx);
            if (!plane_a) {
                put_map(&nbg1[idx], pnd | plane_b_priority(entry));
            } else if (entry & 0x8000u) {
                put_map(&nbg0[idx], blank);
                put_map(&nbg2[idx], pnd);
            } else {
                put_map(&nbg0[idx], pnd);
                put_map(&nbg2[idx], blank);
            }
        }
    }
}

/*
 * Queue the plane entries that differ from the shadow in VRAM chunks written
 * since the last conversion. A column of a 64-cell plane dirties one entry
 * in each of 32 chunks: the shadow keeps the other 15 of each from being
 * converted again (EXP-0064).
 */
static void
update_plane_dirty(const md_vdp_t *vdp, const plane_addrs_t *a, const uint32_t dirty[64],
    bool plane_a, uint16_t base, uint16_t plane_w, uint16_t plane_h, uint32_t blank)
{
    /* Two big-endian entries a word: compare words, then halves. */
    const uint32_t *const md = (const uint32_t *)(const void *)vdp->vram;
    const uint32_t *const shadow = (const uint32_t *)SHADOW_ADDR;
    const uint32_t bytes = (uint32_t)plane_w * plane_h * 2u;
    const uint32_t first = (uint32_t)base >> 5;
    const uint32_t last = ((uint32_t)base + bytes - 1u) >> 5;
    for (uint32_t chunk = first; chunk <= last && !s_map_overflow; chunk++) {
        if (!tile_dirty(dirty, chunk & 2047u)) {
            continue;
        }
        const uint32_t w0 = (chunk & 2047u) << 3;
        for (uint32_t k = 0u; k < 8u; k++) {
            const uint32_t diff = md[w0 + k] ^ shadow[w0 + k];
            if (diff == 0u) {
                continue;
            }
            const uint32_t off = (chunk << 5) + (k << 2);
            if ((diff & 0xFFFF0000u) != 0u && off >= base && off < (uint32_t)base + bytes) {
                put_plane_entry(vdp, a, plane_a, base, (uint16_t)((off - base) >> 1),
                    plane_w, plane_h, blank);
            }
            if ((diff & 0x0000FFFFu) != 0u && off + 2u >= base &&
                off + 2u < (uint32_t)base + bytes) {
                put_plane_entry(vdp, a, plane_a, base, (uint16_t)((off + 2u - base) >> 1),
                    plane_w, plane_h, blank);
            }
        }
    }
}

/* Whether chunk lies in [first, first + count) of the 2048 chunks, wrapping. */
static inline bool
chunk_in(uint32_t chunk, uint32_t first, uint32_t count)
{
    return ((chunk - first) & 2047u) < count;
}

/*
 * Bring the shadow up to date for the dirty chunks of the three maps (byte
 * ranges as chunk ranges), and forget all dirty chunks.
 */
static void
shadow_update(const md_vdp_t *vdp, const uint32_t first[3], const uint32_t count[3])
{
    const uint32_t *const md = (const uint32_t *)(const void *)vdp->vram;
    uint32_t *const shadow = (uint32_t *)SHADOW_ADDR;
    for (uint32_t word_idx = 0u; word_idx < 64u; word_idx++) {
        uint32_t mask = s_map_dirty[word_idx];
        if (mask == 0u) {
            continue;
        }
        s_map_dirty[word_idx] = 0u;
        for (uint32_t bit = 0u; mask != 0u; bit++, mask >>= 1) {
            if ((mask & 1u) == 0u) {
                continue;
            }
            const uint32_t chunk = (word_idx << 5) | bit;
            if (!chunk_in(chunk, first[0], count[0]) && !chunk_in(chunk, first[1], count[1]) &&
                !chunk_in(chunk, first[2], count[2])) {
                continue;
            }
            const uint32_t w0 = chunk << 3;
            for (uint32_t k = 0u; k < 8u; k++) {
                shadow[w0 + k] = md[w0 + k];
            }
        }
    }
}

/* Copy [base, base + bytes) of the guest VRAM to the shadow, wrapping at 64 KiB. */
static VIDEO_COLD void
shadow_copy(const md_vdp_t *vdp, uint32_t base, uint32_t bytes)
{
    uint8_t *const shadow = (uint8_t *)SHADOW_ADDR;
    base &= 0xFFFFu;
    while (bytes != 0u) {
        const uint32_t run = (bytes < 0x10000u - base) ? bytes : 0x10000u - base;
        memcpy(shadow + base, vdp->vram + base, run);
        bytes -= run;
        base = 0u;
    }
}

/*
 * Convert the whole maps into the copy not shown and switch to it at the
 * next commit (a change of layout, or more changes than the queue holds).
 */
static VIDEO_COLD void
rebuild_planes(const md_vdp_t *vdp, uint16_t plane_w, uint16_t plane_h)
{
    const bool h40 = (vdp->reg[12] & 0x01u) != 0u;
    const uint16_t ntab = md_vdp_ntab(vdp);
    const uint16_t ntbb = md_vdp_ntbb(vdp);
    const uint16_t ntwb = md_vdp_ntwb(vdp);
    const uint16_t win_w = h40 ? 64u : 32u;
    const bool win_right = (vdp->reg[17] & 0x80u) != 0u;
    const uint16_t win_hp = (uint16_t)(vdp->reg[17] & 0x1Fu) * 2u;
    const bool win_down = (vdp->reg[18] & 0x80u) != 0u;
    const uint16_t win_vp = (uint16_t)(vdp->reg[18] & 0x1Fu);
    const bool has_win = win_down || win_vp != 0u || win_right || win_hp != 0u;
    const uint16_t plane_bytes = (uint16_t)(plane_w * plane_h * 2u);
    const uint32_t blank_b0 = pnd_2word(B0_BLANK_ADDR, 0u, 0u);
    const uint32_t blank_b1 = pnd_2word(B1_BLANK_ADDR, 0u, 0u);
    const unsigned copy = s_plane_front ^ 1u;
    const plane_addrs_t *const a = &k_planes[copy];
    volatile uint32_t *const nbg0 = (volatile uint32_t *)a->nbg0;
    volatile uint32_t *const nbg1 = (volatile uint32_t *)a->nbg1;
    volatile uint32_t *const nbg2 = (volatile uint32_t *)a->nbg2;
    volatile uint32_t *const nbg3 = (volatile uint32_t *)a->nbg3;
    const uint16_t tile_rows = plane_h < 64u ? plane_h : 64u;
    const uint16_t tile_cols = plane_w < 64u ? plane_w : 64u;

    for (uint16_t md_cy = 0u; md_cy < tile_rows; md_cy++) {
        const uint16_t row_off = (uint16_t)(md_cy * plane_w);
        for (uint16_t md_cx = 0u; md_cx < tile_cols; md_cx++) {
            const uint16_t md_off = (uint16_t)((row_off + md_cx) << 1);
            const uint16_t b_entry = read_vram_word(vdp, (uint16_t)(ntbb + md_off));
            const uint32_t b_pnd = pnd_2word(
                B1_CHARS_ADDR + ((uint32_t)(b_entry & 0x07FFu) << 5),
                (uint8_t)((b_entry >> 13) & 0x03u),
                b_entry) | plane_b_priority(b_entry);
            const uint16_t a_entry = read_vram_word(vdp, (uint16_t)(ntab + md_off));
            const uint32_t a_pnd = pnd_2word(
                B0_CHARS_ADDR + ((uint32_t)(a_entry & 0x07FFu) << 5),
                (uint8_t)((a_entry >> 13) & 0x03u),
                a_entry);
            const uint32_t p0 = (a_entry & 0x8000u) ? blank_b0 : a_pnd;
            const uint32_t p2 = (a_entry & 0x8000u) ? a_pnd : blank_b0;
            for (uint16_t cy = md_cy; cy < 64u; cy = (uint16_t)(cy + plane_h)) {
                const uint16_t dst_row = (uint16_t)(cy << 6);
                for (uint16_t cx = md_cx; cx < 64u; cx = (uint16_t)(cx + plane_w)) {
                    const uint16_t dst_idx = (uint16_t)(dst_row | cx);
                    nbg1[dst_idx] = b_pnd;
                    nbg0[dst_idx] = p0;
                    nbg2[dst_idx] = p2;
                }
            }
        }
    }

    /* The whole window map: the copy holds whatever it showed last. */
    for (uint16_t cy = 0u; cy < 64u; cy++) {
        const bool in_win_v = (cy < 28u) && (win_down ? (cy >= win_vp) : (cy < win_vp));
        const uint16_t dst_row = (uint16_t)(cy << 6);
        for (uint16_t cx = 0u; cx < 64u; cx++) {
            const uint16_t dst_idx = (uint16_t)(dst_row | cx);
            const bool in_win_h = (cx < 40u) && (win_right ? (cx >= win_hp) : (cx < win_hp));
            if ((cy < 28u && cx < win_w) && (in_win_v || in_win_h)) {
                const uint16_t w_off = (uint16_t)(((cy * win_w) + cx) << 1);
                const uint16_t w_entry = read_vram_word(vdp, (uint16_t)(ntwb + w_off));
                nbg3[dst_idx] = pnd_2word(
                    B1_CHARS_ADDR + ((uint32_t)(w_entry & 0x07FFu) << 5),
                    (uint8_t)((w_entry >> 13) & 0x03u),
                    w_entry);
            } else {
                nbg3[dst_idx] = blank_b1;
            }
        }
    }
    s_nbg3_cleared = true;
    s_nbg3_has_win = has_win;
    /* Entries queued for the copy being replaced are moot. */
    s_map_count = 0u;
    select_map_copy(copy);
    s_plane_front = (uint8_t)copy;
    shadow_copy(vdp, ntab, plane_bytes);
    shadow_copy(vdp, ntbb, plane_bytes);
    shadow_copy(vdp, ntwb, (uint32_t)win_w * 28u * 2u);
    VIDEO_STAT(saturn_video_stats.map_flips++);
}

/*
 * Bring the planes up to the guest state without writing what the VDP2 is
 * reading (EXP-0064):
 * - a change of layout or base (or the first frame) converts everything
 *   into the map copy not shown and switches to it at the next commit;
 * - otherwise changed entries are queued for the shown copy and written
 *   at that commit;
 * - a uniform horizontal scroll uses the scroll registers with line scroll
 *   off, as the vertical scroll does; per-line or per-cell scroll is written
 *   into the line scroll table copy not shown, which the commit selects.
 */
static void
sync_planes(const md_vdp_t *vdp, bool force_full)
{
    const uint32_t *const dirty = s_map_dirty;
    const bool h40 = (vdp->reg[12] & 0x01u) != 0u;
    const uint16_t ntab = md_vdp_ntab(vdp);
    const uint16_t ntbb = md_vdp_ntbb(vdp);
    const uint16_t ntwb = md_vdp_ntwb(vdp);
    const uint16_t hscb = md_vdp_hscb(vdp);

    uint16_t plane_w;
    uint16_t plane_h;
    plane_size(vdp, &plane_w, &plane_h);

    const uint16_t win_w = h40 ? 64u : 32u;
    const bool win_right = (vdp->reg[17] & 0x80u) != 0u;
    const uint16_t win_hp = (uint16_t)(vdp->reg[17] & 0x1Fu) * 2u;
    const bool win_down = (vdp->reg[18] & 0x80u) != 0u;
    const uint16_t win_vp = (uint16_t)(vdp->reg[18] & 0x1Fu);

    const uint16_t plane_bytes = (uint16_t)(plane_w * plane_h * 2u);
    const uint16_t win_scan_rows = (!win_right && win_hp == 0u && !win_down)
        ? (win_vp < 28u ? win_vp : 28u)
        : 28u;
    const uint16_t win_scan_bytes = (uint16_t)(win_w * win_scan_rows * 2u);
    const bool ab_layout = force_full
        || (vdp->reg[16] != s_prev_reg[16])
        || (vdp->reg[12] != s_prev_reg[12]);
    const bool update_b = ab_layout || (vdp->reg[4] != s_prev_reg[4]);
    const bool update_a = ab_layout || (vdp->reg[2] != s_prev_reg[2]);
    const bool update_w = force_full
        || (vdp->reg[12] != s_prev_reg[12])
        || (vdp->reg[3] != s_prev_reg[3])
        || (vdp->reg[17] != s_prev_reg[17])
        || (vdp->reg[18] != s_prev_reg[18]);
    const bool has_win = win_down || win_vp != 0u || win_right || win_hp != 0u;
    bool full = update_a || update_b ||
        (update_w && (!s_nbg3_cleared || has_win || s_nbg3_has_win));
    const bool dirty_w = !update_w && range_dirty(dirty, ntwb, win_scan_bytes);
    const bool update_hs = force_full
        || (vdp->reg[11] != s_prev_reg[11])
        || (vdp->reg[12] != s_prev_reg[12])
        || (vdp->reg[13] != s_prev_reg[13])
        || (vdp->reg[16] != s_prev_reg[16])
#ifdef PORT_RENDER_NATIVE
        || sor2_render.hs_changed;
    sor2_render.hs_changed = false;
#else
        || range_dirty(dirty, hscb, 1024u);
#endif

    const uint32_t blank_b0 = pnd_2word(B0_BLANK_ADDR, 0u, 0u);
    const uint32_t blank_b1 = pnd_2word(B1_BLANK_ADDR, 0u, 0u);

    if (!full) {
        const plane_addrs_t *const a = &k_planes[s_plane_front];
        if (range_dirty(dirty, ntbb, plane_bytes)) {
            update_plane_dirty(vdp, a, dirty, false, ntbb, plane_w, plane_h, blank_b1);
        }
        if (range_dirty(dirty, ntab, plane_bytes)) {
            update_plane_dirty(vdp, a, dirty, true, ntab, plane_w, plane_h, blank_b0);
        }
        if (dirty_w) {
            /* Only cells inside the window show plane W entries; others stay blank. */
            const uint16_t *const shadow = (const uint16_t *)SHADOW_ADDR;
            volatile uint32_t *const nbg3 = (volatile uint32_t *)a->nbg3;
            const uint32_t first = (uint32_t)ntwb >> 5;
            const uint32_t last = ((uint32_t)ntwb + win_scan_bytes - 1u) >> 5;
            for (uint32_t chunk = first; chunk <= last; chunk++) {
                if (!tile_dirty(dirty, chunk & 2047u)) {
                    continue;
                }
                for (uint32_t off = chunk << 5; off < (chunk << 5) + 32u; off += 2u) {
                    if (off < ntwb || off >= (uint32_t)ntwb + win_scan_bytes) {
                        continue;
                    }
                    /* win_w is 32 or 64 cells. */
                    const uint16_t index = (uint16_t)((off - ntwb) >> 1);
                    const uint16_t cy = (uint16_t)(h40 ? index >> 6 : index >> 5);
                    const uint16_t cx = (uint16_t)(index & (uint16_t)(win_w - 1u));
                    const bool in_win_v = win_down ? (cy >= win_vp) : (cy < win_vp);
                    const bool in_win_h = (cx < 40u) && (win_right ? (cx >= win_hp) : (cx < win_hp));
                    if (cy >= 28u || !(in_win_v || in_win_h)) {
                        continue;
                    }
                    const uint16_t w_entry = read_vram_word(vdp, (uint16_t)off);
                    if (w_entry == shadow[(off & 0xFFFFu) >> 1]) {
                        continue;
                    }
                    put_map(&nbg3[(cy << 6) | cx], pnd_2word(
                        B1_CHARS_ADDR + ((uint32_t)(w_entry & 0x07FFu) << 5),
                        (uint8_t)((w_entry >> 13) & 0x03u),
                        w_entry));
                }
            }
        }
        if (s_map_overflow) {
            /* Too many changes for the queue: convert everything into the
             * copy not shown instead of writing the shown one now. */
            s_map_overflow = false;
            s_map_count = 0u;
            full = true;
            VIDEO_STAT(saturn_video_stats.map_over++);
        } else {
            VIDEO_STAT(saturn_video_stats.map_staged += s_map_count);
        }
    }
    if (full) {
        rebuild_planes(vdp, plane_w, plane_h);
    }

    if (update_hs) {
        const uint16_t mask_x = (uint16_t)(plane_w * 8u - 1u);
        const uint8_t hscroll_mode = vdp->reg[11] & 0x03u;
        if (hscroll_mode == 0u) {
            const uint16_t hsa0 = hs_word(vdp, hscb, 0u) & 0x03FFu;
            const uint16_t hsb0 = hs_word(vdp, hscb, 2u) & 0x03FFu;
            s_ls_sx_a = (uint16_t)((0u - hsa0) & mask_x);
            s_ls_sx_b = (uint16_t)((0u - hsb0) & mask_x);
            if (s_ls_on || force_full) {
                select_line_scroll(s_ls_front, false);
                s_ls_on = false;
            }
        } else {
            const unsigned copy = s_ls_front ^ 1u;
            volatile fix16_t *const ls0 = (volatile fix16_t *)k_planes[copy].ls0;
            volatile fix16_t *const ls1 = (volatile fix16_t *)k_planes[copy].ls1;
#ifdef PORT_RENDER_NATIVE
            sor2_render_line_scroll(hscroll_mode, mask_x, ls0, ls1);
#else
            if (hscroll_mode == 2u) {
                for (uint16_t cell = 0u; cell < SCREEN_HEIGHT; cell = (uint16_t)(cell + 8u)) {
                    const uint16_t hsa = hs_word(vdp, hscb, (uint16_t)(cell * 4u)) & 0x03FFu;
                    const uint16_t hsb = hs_word(vdp, hscb, (uint16_t)(cell * 4u + 2u)) & 0x03FFu;
                    const fix16_t va = (fix16_t)((uint32_t)((0u - hsa) & mask_x) << 16);
                    const fix16_t vb = (fix16_t)((uint32_t)((0u - hsb) & mask_x) << 16);
                    for (uint16_t dy = 0u; dy < 8u; dy++) {
                        ls0[cell + dy] = va;
                        ls1[cell + dy] = vb;
                    }
                }
            } else {
                for (uint16_t y = 0u; y < SCREEN_HEIGHT; y++) {
                    const uint16_t h_row = (hscroll_mode == 1u) ? (y & 7u) : y;
                    const uint16_t hsa = hs_word(vdp, hscb, (uint16_t)(h_row * 4u)) & 0x03FFu;
                    const uint16_t hsb = hs_word(vdp, hscb, (uint16_t)(h_row * 4u + 2u)) & 0x03FFu;
                    const uint16_t sx_a = (uint16_t)((0u - hsa) & mask_x);
                    const uint16_t sx_b = (uint16_t)((0u - hsb) & mask_x);
                    ls0[y] = (fix16_t)((uint32_t)sx_a << 16);
                    ls1[y] = (fix16_t)((uint32_t)sx_b << 16);
                }
            }
#endif
            select_line_scroll(copy, true);
            s_ls_front = (uint8_t)copy;
            s_ls_on = true;
        }
    }

    /*
     * The shadow follows the maps' chunks converted (or found unchanged).
     * Chunks outside the maps are not kept: a map moving onto them is a
     * full conversion, which copies its range.
     */
    if (s_has_map_dirty) {
        const uint32_t win_bytes = (uint32_t)win_w * 28u * 2u;
        const uint32_t first[3] = { (uint32_t)ntab >> 5, (uint32_t)ntbb >> 5, (uint32_t)ntwb >> 5 };
        const uint32_t count[3] = {
            (((uint32_t)ntab & 31u) + plane_bytes + 31u) >> 5,
            (((uint32_t)ntbb & 31u) + plane_bytes + 31u) >> 5,
            (((uint32_t)ntwb & 31u) + win_bytes + 31u) >> 5,
        };
        shadow_update(vdp, first, count);
        s_has_map_dirty = false;
    }
    memcpy(s_prev_reg, vdp->reg, sizeof(s_prev_reg));
}

/* The scroll registers, committed with the maps and queues at the VBlank. */
static uint32_t s_scroll_regs[5];

static void
sync_scroll_registers(const md_vdp_t *vdp)
{
    uint16_t plane_w;
    uint16_t plane_h;
    plane_size(vdp, &plane_w, &plane_h);
    const uint16_t mask_x = (uint16_t)(plane_w * 8u - 1u);
    const uint16_t mask_y = (uint16_t)(plane_h * 8u - 1u);
    const uint16_t hsa0 = hs_word(vdp, md_vdp_hscb(vdp), 0u) & 0x03FFu;
    const uint16_t row0_a = (uint16_t)((0u - hsa0) & mask_x);
    const uint16_t vs_a = vs_word(vdp, 0u) & mask_y;
    const uint16_t vs_b = vs_word(vdp, 1u) & mask_y;
#ifdef PORT_RENDER_NATIVE
    /* Column scroll (EXP-0099): the vertical cell scroll table holds the
     * whole vertical scroll of NBG0 and NBG1; NBG2 keeps column 0's. */
    const bool columns = (vdp->reg[11] & 0x04u) != 0u;
    const uint16_t vs_n0 = columns ? 0u : vs_a;
    const uint16_t vs_n1 = columns ? 0u : vs_b;
#else
    const uint16_t vs_n0 = vs_a;
    const uint16_t vs_n1 = vs_b;
#endif
    const uint16_t sx_a = s_ls_on ? 0u : s_ls_sx_a;
    const uint16_t sx_b = s_ls_on ? 0u : s_ls_sx_b;
    /* What goes to the scroll registers, for the digest's parts (EXP-0098). */
    s_scroll_regs[0] = sx_a;
    s_scroll_regs[1] = sx_b;
    s_scroll_regs[2] = vs_n0;
    s_scroll_regs[3] = vs_n1;
    s_scroll_regs[4] = row0_a;
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG0, (fix16_t)((uint32_t)sx_a << 16));
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG1, (fix16_t)((uint32_t)sx_b << 16));
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG0, (fix16_t)((uint32_t)vs_n0 << 16));
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG1, (fix16_t)((uint32_t)vs_n1 << 16));
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG2, (fix16_t)((uint32_t)row0_a << 16));
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG2, (fix16_t)((uint32_t)vs_a << 16));
}

#ifdef PORT_RENDER_NATIVE
/*
 * Column scroll (EXP-0099): with register 11 bit 2 the Genesis scrolls
 * each 16-pixel screen column by its own VSRAM pair (plane A even, plane
 * B odd). The VDP2's vertical cell scroll table gives NBG0 and NBG1 one
 * value per 8-dot cell, interleaved NBG0, NBG1; two copies in bank A0,
 * the one not shown written and selected for the commit. Its enable bits
 * share SCRCTL with line scroll, whose saved words (select_line_scroll)
 * leave them clear, so they are set again every frame here.
 */
#define VCS_ADDR(copy) A0_ADDR((copy) != 0u ? 0x08C00UL : 0x08800UL)
#define SCRCTL_VCSC 0x0101u /* VCSC0 (NBG0) and VCSC1 (NBG1) */
static uint8_t s_vcs_reg11, s_vcs_reg12, s_vcs_reg16;

static void
sync_column_scroll(const md_vdp_t *vdp, bool force_full)
{
    vdp2_registers_t *const r = vdp2_regs_get();
    if ((vdp->reg[11] & 0x04u) == 0u) {
        if (s_vcs_on) {
            r->scrctl = (uint16_t)(r->scrctl & ~SCRCTL_VCSC);
            s_vcs_on = false;
        }
        sor2_render.vs_changed = false;
        return;
    }
    if (force_full || !s_vcs_on || sor2_render.vs_changed || vdp->reg[11] != s_vcs_reg11 ||
        vdp->reg[12] != s_vcs_reg12 || vdp->reg[16] != s_vcs_reg16) {
        uint16_t plane_w;
        uint16_t plane_h;
        plane_size(vdp, &plane_w, &plane_h);
        const uint16_t mask_y = (uint16_t)(plane_h * 8u - 1u);
        const unsigned copy = s_vcs_front ^ 1u;
        volatile uint32_t *const t = (volatile uint32_t *)VCS_ADDR(copy);
        /* 41 cells: a fine horizontal scroll shows part of one more. */
        for (uint32_t cell = 0u; cell <= 40u; cell++) {
            const uint32_t col = cell >> 1;
            const uint32_t a = col < 20u ? (uint32_t)(sor2_render.vsram[2u * col] & mask_y) : 0u;
            const uint32_t b = col < 20u ? (uint32_t)(sor2_render.vsram[2u * col + 1u] & mask_y) : 0u;
            t[2u * cell] = a << 16;
            t[2u * cell + 1u] = b << 16;
        }
        const uint32_t addr = (uint32_t)VCS_ADDR(copy);
        r->vcstau = (uint16_t)((addr >> 17) & 7u);
        r->vcstal = (uint16_t)(addr >> 1);
        s_vcs_front = (uint8_t)copy;
        s_vcs_reg11 = vdp->reg[11];
        s_vcs_reg12 = vdp->reg[12];
        s_vcs_reg16 = vdp->reg[16];
        sor2_render.vs_changed = false;
    }
    r->scrctl = (uint16_t)(r->scrctl | SCRCTL_VCSC);
    s_vcs_on = true;
}
#endif

/*
 * A VDP1 command as its eight 32-bit words in memory (big-endian: word k
 * holds the halfwords 2k and 2k + 1), stored into `dst` from registers
 * (EXP-0080): built field by field in a local command and copied whole, it
 * cost a stack round trip per sprite column.
 */
typedef uint32_t __attribute__((__may_alias__)) sv_u32_alias_t;
#if !defined(__BYTE_ORDER__) || __BYTE_ORDER__ != __ORDER_BIG_ENDIAN__
#error "put_cmd_words assumes a big-endian target"
#endif

static inline uint32_t
cmd_word(const vdp1_cmdt_t *cmd, unsigned k)
{
    return ((const sv_u32_alias_t *)(const void *)cmd)[k];
}

static inline void
put_cmd_words(vdp1_cmdt_t *dst, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3,
    uint32_t w4, uint32_t w5, uint32_t w6, uint32_t w7)
{
    sv_u32_alias_t *const d = (sv_u32_alias_t *)(void *)dst;
    d[0] = w0;
    d[1] = w1;
    d[2] = w2;
    d[3] = w3;
    d[4] = w4;
    d[5] = w5;
    d[6] = w6;
    d[7] = w7;
}

static uint16_t
build_vdp1_sprites(const md_vdp_t *vdp, uint32_t chars_base)
{
    const bool h40 = (vdp->reg[12] & 0x01u) != 0u;
    const vdp1_cmdt_draw_mode_t mode = {
        .bits.color_mode = CMDT_PMOD_CM_COLOR_BANK_16_COLORS,
        .bits.end_code_disable = true,
    };
    vdp1_cmdt_t base_cmd = { 0 };
    vdp1_cmdt_normal_sprite_set(&base_cmd);
    vdp1_cmdt_param_draw_mode_set(&base_cmd, mode);
    /* Words 4-7 (vertices B-D, gouraud) are the base command's in every sprite. */
    const uint32_t c4 = cmd_word(&base_cmd, 4u);
    const uint32_t c5 = cmd_word(&base_cmd, 5u);
    const uint32_t c6 = cmd_word(&base_cmd, 6u);
    const uint32_t c7 = cmd_word(&base_cmd, 7u);
    /*
     * Words 0-1 (control, link, draw mode, color) depend only on priority,
     * palette and the two flips: all 32 pairs made once, by the same setters
     * on the same base command, instead of per sprite (EXP-0094).
     */
    static uint32_t s_head_words[32][2];
    static bool s_head_words_ready;
    if (!s_head_words_ready) {
        for (uint32_t k = 0u; k < 32u; k++) {
            vdp1_cmdt_color_bank_t cb = { .raw = 0u };
            cb.type_0.data.pr = (k >> 4) & 1u;
            cb.type_0.data.cc = 0u;
            cb.type_0.data.dc = (uint16_t)(((k >> 2) & 3u) << 4);
            vdp1_cmdt_t sp_cmd = base_cmd;
            vdp1_cmdt_param_color_mode0_set(&sp_cmd, cb);
            vdp1_cmdt_param_horizontal_flip_set(&sp_cmd, (k & 1u) != 0u);
            vdp1_cmdt_param_vertical_flip_set(&sp_cmd, (k & 2u) != 0u);
            s_head_words[k][0] = cmd_word(&sp_cmd, 0u);
            s_head_words[k][1] = cmd_word(&sp_cmd, 1u);
        }
        s_head_words_ready = true;
    }

#ifdef PORT_RENDER_NATIVE
    /* EXP-0099: the commands from the sprite table snapshot (sor2_render.c). */
    static rnd_sprite_words_t s_words;
    static bool s_words_ready;
    if (!s_words_ready) {
        memcpy(s_words.head, s_head_words, sizeof(s_words.head));
        s_words.tail[0] = c4;
        s_words.tail[1] = c5;
        s_words.tail[2] = c6;
        s_words.tail[3] = c7;
        s_words_ready = true;
    }
    (void)vdp;
    const uint16_t cmd_idx = sor2_render_build_sprites(&s_words, h40,
        (uint16_t)(chars_base >> 3), (rnd_word_t (*)[8])(void *)&s_cmdts[0], 2u,
        (uint16_t)(MAX_VDP1_SPRITE_CMDS + 2u));
#else
    const uint16_t max_sat = h40 ? 80u : 64u;
    const uint16_t satb = md_vdp_satb(vdp);

    bool visited[MAX_MD_SAT];
    memset(visited, 0, sizeof(visited));

    uint16_t sat_count = 0u;
    uint16_t idx = 0u;
    while (sat_count < max_sat && !visited[idx]) {
        visited[idx] = true;
        s_sat_order[sat_count++] = (uint8_t)idx;
        const uint16_t w1 = sat_word(vdp, satb, idx, 1u);
        const uint16_t next_link = w1 & 0x007Fu;
        if (next_link == 0u || next_link >= max_sat) {
            break;
        }
        idx = next_link;
    }

    uint16_t cmd_idx = 2u;

    /* Emit Mega Drive SAT back-to-front so sprite 0 draws last (on top). */
    for (int32_t s = (int32_t)sat_count - 1; s >= 0; s--) {
        const uint16_t sat_i = s_sat_order[s];
        const uint16_t w0 = sat_word(vdp, satb, sat_i, 0u);
        const uint16_t w1 = sat_word(vdp, satb, sat_i, 1u);
        const uint16_t w2 = sat_word(vdp, satb, sat_i, 2u);
        const uint16_t w3 = sat_word(vdp, satb, sat_i, 3u);

        const int16_t sy0 = (int16_t)((int32_t)(w0 & 0x03FFu) - 128);
        const uint16_t v_cells = (uint16_t)(((w1 >> 8) & 0x03u) + 1u);
        if (sy0 >= SCREEN_HEIGHT || sy0 + (int16_t)(v_cells * 8u) <= 0) {
            continue;
        }
        const int16_t sx0 = (int16_t)((int32_t)(w3 & 0x01FFu) - 128);
        const uint16_t h_cells = (uint16_t)(((w1 >> 10) & 0x03u) + 1u);
        if (sx0 >= SCREEN_WIDTH || sx0 + (int16_t)(h_cells * 8u) <= 0) {
            continue;
        }
        const bool vflip = (w2 & 0x1000u) != 0u;
        const bool hflip = (w2 & 0x0800u) != 0u;
        const uint16_t base_tile = w2 & 0x07FFu;

        /* Priority (bit 15), palette (bits 14-13), V and H flip (12, 11). */
        const uint32_t *const head = s_head_words[((w2 >> 15) & 1u) << 4 |
                                                  ((w2 >> 13) & 3u) << 2 |
                                                  (vflip ? 2u : 0u) | (hflip ? 1u : 0u)];
        const uint32_t c0 = head[0];
        const uint32_t c1 = head[1];

        for (uint16_t col = 0u; col < h_cells; col++) {
            const uint16_t src_col = hflip ? (uint16_t)(h_cells - 1u - col) : col;
            const int16_t cx = (int16_t)(sx0 + (int16_t)(col * 8u));
            if (cx <= -8 || cx >= SCREEN_WIDTH) {
                continue;
            }
            const uint16_t col_tile = (uint16_t)((base_tile + src_col * v_cells) & 0x07FFu);
            if (col_tile + v_cells <= 2048u) {
                /* Mega Drive sprites are column-major, so each 8 px column is contiguous. */
                if (cmd_idx >= (uint16_t)(MAX_VDP1_SPRITE_CMDS + 2u)) {
                    break;
                }
                /* Word 2: char base (vdp1_cmdt_param_char_base_set) and size
                 * (vdp1_cmdt_param_size_set, 8 x v_cells * 8); word 3: XA, YA. */
                const uint32_t c2 =
                    ((uint32_t)((VDP1_VRAM(chars_base + ((uint32_t)col_tile << 5)) >> 3) &
                                0xFFFFu) << 16) |
                    ((((8u >> 3) << 8) | (uint32_t)(v_cells * 8u)) & 0x3FFFu);
                const uint32_t c3 = ((uint32_t)(uint16_t)cx << 16) | (uint16_t)sy0;
                put_cmd_words(&s_cmdts[cmd_idx++], c0, c1, c2, c3, c4, c5, c6, c7);
                continue;
            }
            for (uint16_t row = 0u; row < v_cells; row++) {
                if (cmd_idx >= (uint16_t)(MAX_VDP1_SPRITE_CMDS + 2u)) {
                    break;
                }
                const int16_t cy = (int16_t)(sy0 + (int16_t)(row * 8u));
                if (cy <= -8 || cy >= SCREEN_HEIGHT) {
                    continue;
                }
                const uint16_t src_row = vflip ? (uint16_t)(v_cells - 1u - row) : row;
                const uint16_t tile = (uint16_t)((col_tile + src_row) & 0x07FFu);

                const uint32_t c2 =
                    ((uint32_t)((VDP1_VRAM(chars_base + ((uint32_t)tile << 5)) >> 3) &
                                0xFFFFu) << 16) |
                    ((((8u >> 3) << 8) | 8u) & 0x3FFFu);
                const uint32_t c3 = ((uint32_t)(uint16_t)cx << 16) | (uint16_t)cy;
                put_cmd_words(&s_cmdts[cmd_idx++], c0, c1, c2, c3, c4, c5, c6, c7);
            }
        }
    }

#endif

    vdp1_cmdt_t end_cmd = { 0 };
    vdp1_cmdt_end_set(&end_cmd);
    s_cmdts[cmd_idx] = end_cmd;
    return (uint16_t)(cmd_idx + 1u);
}

/* Move the sprite commands of s_cmdts to the other tile store. */
static void
retarget_sprite_cmds(uint16_t cmd_count, unsigned store)
{
    const uint16_t step = store != 0u ? VDP1_SRCA_STEP : (uint16_t)(0u - VDP1_SRCA_STEP);
#ifdef PORT_SLAVE_SPRITES
    vdp1_cmdt_t *const cmdts = s_cmdts_rd;
    for (uint16_t i = 2u; i + 1u < cmd_count; i++) {
        cmdts[i].cmd_srca = (uint16_t)(cmdts[i].cmd_srca + step);
    }
#else
    for (uint16_t i = 2u; i + 1u < cmd_count; i++) {
        s_cmdts[i].cmd_srca = (uint16_t)(s_cmdts[i].cmd_srca + step);
    }
#endif
}

#ifdef PORT_SLAVE_SPRITES
/* SCU DSTA: a DMA level in operation (D0MV, D1MV, D2MV). */
#define SV_SCU_DSTA 0x25FE007CUL
#define SV_DSTA_MOVING 0x00001110UL
/* A join that waits this many VBlanks is a lost job: it never returns. */
#define SV_JOIN_LIMIT 300u

VIDEO_COLD void
saturn_video_slave_mode_set(uint8_t mode)
{
    s_slave_mode = mode;
    s_cmdts_rd = (mode == SV_SLAVE_C) ? SV_CT(&s_cmdts[0]) : &s_cmdts[0];
    volatile sv_job_t *const j = SV_JOB;
    j->req_gen = 0u;
    j->done_gen = 0u;
    j->delay = 0u;
    j->jobs = 0u;
    s_job_gen = 0u;
}

uint32_t
saturn_video_slave_signature(void)
{
    return SV_SIG;
}

/* Runs on the slave SH-2, called by Yaul's polling loop after each notify. */
void
saturn_video_slave_entry(void)
{
    /* Its cache starts off (EXP-0055); its FRT counts as the master's. */
    cpu_cache_enable();
    MEMORY_WRITE(8, CPU(TCR), (uint8_t)((MEMORY_READ(8, CPU(TCR)) & ~0x03u) |
        CPU_FRT_CLOCK_DIV_128));
    SV_SIG = 0x51A7E000UL | (uint32_t)cpu_dual_executor_get();
    volatile sv_job_t *const j = SV_JOB;
    const uint32_t gen = j->req_gen;
    if (gen == j->done_gen) {
        return; /* the boot notify: nothing published */
    }
    const uint16_t t0 = cpu_frt_count_get();
    cpu_cache_purge(); /* no line the master has since rewritten stays cached */
    const md_vdp_t *const vdp = j->vdp;
    const uint32_t chars_base = j->chars_base;
    const uint32_t delay = j->delay;
    while ((uint16_t)(cpu_frt_count_get() - t0) < delay) {
    }
    /* A null descriptor is mode E's empty job. */
    const uint16_t n = vdp != NULL ? build_vdp1_sprites(vdp, chars_base) : 0u;
    j->cmd_count = n;
    j->ticks = (uint16_t)(cpu_frt_count_get() - t0);
    j->jobs = j->jobs + 1u;
    j->done_gen = gen; /* last: the result is written */
}

static void
sv_publish(const md_vdp_t *vdp, uint32_t chars_base)
{
    volatile sv_job_t *const j = SV_JOB;
    if ((MEMORY_READ(32, SV_SCU_DSTA) & SV_DSTA_MOVING) != 0u) {
        saturn_video_slave_stats.dma_busy++;
        while ((MEMORY_READ(32, SV_SCU_DSTA) & SV_DSTA_MOVING) != 0u) {
        }
    }
    j->vdp = vdp;
    j->chars_base = chars_base;
#ifdef SLAVE_DELAY
    /* Verification: every seventh job starts SLAVE_DELAY ticks late. */
    j->delay = (s_job_gen % 7u == 3u) ? (uint32_t)SLAVE_DELAY : 0u;
#endif
    if (vdp == NULL) {
        j->delay = (s_job_gen & 1u) != 0u ? 256u : 0u; /* the next job's parity */
    }
    j->req_gen = ++s_job_gen;
    cpu_dual_slave_notify();
}

/* Wait for the current job; returns its command count. */
static uint16_t
sv_join(bool *was_done)
{
    volatile sv_job_t *const j = SV_JOB;
    const uint32_t gen = s_job_gen;
    *was_done = j->done_gen == gen;
    if (!*was_done) {
        const uint32_t v0 = s_vblank_in;
        while (j->done_gen != gen) {
            if (s_vblank_in - v0 > SV_JOIN_LIMIT) {
                saturn_video_slave_stats.join_max = 0xFFFFFFFFUL; /* lost: hang here */
            }
        }
    }
    return (uint16_t)j->cmd_count;
}

static inline uint16_t
sv_sat16(uint16_t ticks)
{
    return ticks > 0xFFFEu ? 0xFFFEu : ticks;
}

/* Account one rebuilt list: tp0 stale decision, tp1 published, tp2 planes
 * done, tp3 list ready. */
static void
sv_account(bool on_slave, bool was_done, uint16_t tp0, uint16_t tp1, uint16_t tp2,
    uint16_t tp3, uint16_t cmds)
{
    saturn_video_slave_stats_t *const st = &saturn_video_slave_stats;
    const uint16_t planes = (uint16_t)(tp2 - tp1);
    const uint16_t tail = (uint16_t)(tp3 - tp2);
    st->rebuilds++;
    st->cmds += cmds;
    st->plane_ticks += planes;
    uint16_t build;
    if (on_slave) {
        const uint16_t publish = (uint16_t)(tp1 - tp0);
        build = (uint16_t)SV_JOB->ticks;
        st->publish_ticks += publish;
        st->join_ticks += tail;
        if (tail > st->join_max) {
            st->join_max = tail;
        }
        st->join_zero += was_done ? 1u : 0u;
        st->jobs_done = SV_JOB->jobs;
        saturn_video_last_wait = sv_sat16(tail);
    } else {
        build = tail;
        st->overlap_ticks += build < planes ? build : planes;
        saturn_video_last_wait = sv_sat16(planes);
    }
    st->build_ticks += build;
    if (build > st->build_max) {
        st->build_max = build;
    }
    saturn_video_last_build = sv_sat16(build);
}

#ifdef BENCH_VERIFY
/* Fold the command table the VDP1 received at the last hand-over into
 * v1seq, read back from VDP1 VRAM once the SCU DMA has finished. */
static VIDEO_COLD void
sv_v1seq_fold(void)
{
    while ((MEMORY_READ(32, SV_SCU_DSTA) & SV_DSTA_MOVING) != 0u) {
    }
    const volatile uint16_t *const table = (const volatile uint16_t *)VDP1_VRAM(0);
    const uint16_t back = s_list_store != 0u ? VDP1_SRCA_STEP : 0u;
    uint32_t d = saturn_video_slave_stats.v1seq;
    d = (d ^ s_v1seq_cmds) * UINT32_C(16777619);
    for (uint16_t i = 0u; i < s_v1seq_cmds; i++) {
        for (uint16_t k = 0u; k < 16u; k++) {
            uint16_t h = table[i * 16u + k];
            if (k == 4u && i >= 2u && i + 1u < s_v1seq_cmds) {
                h = (uint16_t)(h - back); /* cmd_srca as if in store 0 */
            }
            d = (d ^ h) * UINT32_C(16777619);
        }
    }
    saturn_video_slave_stats.v1seq = d;
}
#endif
#endif

#ifdef PORT_BENCH
/* The VDP2 line counter, latched now (EXP-0064). */
static uint16_t
video_line(void)
{
    vdp2_tvmd_extern_latch();
    return vdp2_tvmd_vcount_get();
}
#endif

void
saturn_video_wait(void)
{
    VIDEO_WAIT(vdp2_sync_wait());
}

void
saturn_video_sync(md_vdp_t *vdp)
{
    saturn_video_present(vdp);
    saturn_video_wait();
}

void
saturn_video_present(md_vdp_t *vdp)
{
    if (s_commit_ready) {
        /*
         * The last frame is not committed yet (the callers never present
         * twice between VBlanks, EXP-0025): let its commit happen first, so
         * that the registers and queues of this frame are not taken half
         * written.
         */
        VIDEO_STAT(saturn_video_stats.late_commits++);
        VIDEO_WAIT(vdp2_sync_wait());
        if (s_commit_ready) {
            const uint8_t mask = cpu_intc_mask_get();
            cpu_intc_mask_set(15);
            commit_staged();
            s_commit_ready = false;
            cpu_intc_mask_set(mask);
        }
    }
    saturn_video_convert_start_frt = cpu_frt_count_get();
#ifdef PORT_SLAVE_SPRITES
    saturn_video_last_build = 0xFFFFu;
    saturn_video_last_wait = 0xFFFFu;
#ifdef BENCH_VERIFY
    sv_v1seq_fold();
#endif
#endif
#ifdef PORT_BENCH
    const uint32_t start_vblank = s_vblank_in;
    const bool start_in_vblank = vdp2_tvmd_vblank_in();
    saturn_video_stats.presents++;
    saturn_video_stats.up_lines += video_line();
#endif
#ifdef PORT_RENDER_NATIVE
    /* A sprite table or line scroll base moved with no VRAM write after. */
    sor2_render_sync_bases(vdp);
#endif
    if (CRAM_PENDING(vdp)) {
        convert_cram(vdp);
    }
    upload_tiles(vdp);

    const bool disp = (vdp->reg[1] & 0x40u) != 0u;
    uint16_t cmd_count = 3u;

    if (disp) {
        if (!s_display_on || (vdp->reg[7] != s_prev_reg[7])) {
            const uint8_t bg_idx = vdp->reg[7] & 0x3Fu;
            stage_back_color(md_cram_to_rgb1555(GUEST_CRAM(vdp)[bg_idx]));
        }
#ifdef SATURN_VIDEO_FULL_SYNC
        const bool force_full = true; /* reference mode for EXP-0022 checks */
#else
        const bool force_full = s_force_full_sync;
#endif
        s_force_full_sync = false;
        /*
         * The command list depends on the sprite table cache, its base and
         * the display width: rebuild it only when one of them changed
         * (EXP-0025). Tile pixels are uploaded separately.
         */
#ifdef PORT_RENDER_NATIVE
        const bool sat_new = sor2_render.sat_changed;
#else
        const bool sat_new = vdp->sat_dirty;
#endif
        const bool sprites_stale = force_full || s_sprite_cmds == 0u || sat_new ||
            vdp->reg[5] != s_prev_reg[5] || vdp->reg[12] != s_prev_reg[12];
#ifdef PORT_SLAVE_SPRITES
        /* The job is published once the tile store is chosen and the stale
         * decision made, before the planes update s_prev_reg. */
        const bool on_slave = sprites_stale && s_slave_mode == SV_SLAVE_C;
        const uint16_t tp0 = cpu_frt_count_get();
        if (on_slave) {
            sv_publish(vdp, VDP1_CHARS_BASE(s_v1_store));
        }
        if (sprites_stale && s_slave_mode == SV_SLAVE_E) {
            const uint16_t te0 = cpu_frt_count_get();
            sv_publish(NULL, 0u);
            bool done_e;
            (void)sv_join(&done_e);
            const uint16_t rt = (uint16_t)(cpu_frt_count_get() - te0);
            if ((s_job_gen & 1u) != 0u) {
                saturn_video_slave_stats.rt0_ticks += rt;
                saturn_video_slave_stats.rt0_n++;
            } else {
                saturn_video_slave_stats.rt1_ticks += rt;
                saturn_video_slave_stats.rt1_n++;
            }
        }
        const uint16_t tp1 = cpu_frt_count_get();
#endif
        sync_planes(vdp, force_full);
        sync_scroll_registers(vdp);
#ifdef PORT_RENDER_NATIVE
        sync_column_scroll(vdp, force_full);
#endif
#ifdef PORT_SLAVE_SPRITES
        const uint16_t tp2 = cpu_frt_count_get();
        saturn_video_slave_stats.presents_shown++;
#endif
        if (sprites_stale) {
#ifdef PORT_SLAVE_SPRITES
            bool was_done = false;
            if (on_slave) {
                s_sprite_cmds = sv_join(&was_done);
            } else {
                s_sprite_cmds = build_vdp1_sprites(vdp, VDP1_CHARS_BASE(s_v1_store));
            }
            sv_account(on_slave, was_done, tp0, tp1, tp2, cpu_frt_count_get(), s_sprite_cmds);
#else
            s_sprite_cmds = build_vdp1_sprites(vdp, VDP1_CHARS_BASE(s_v1_store));
#endif
            s_list_store = s_v1_store;
            vdp->sat_dirty = false;
#ifdef PORT_RENDER_NATIVE
            sor2_render.sat_changed = false;
#endif
        } else if (s_list_store != s_v1_store) {
            retarget_sprite_cmds(s_sprite_cmds, s_v1_store);
            s_list_store = s_v1_store;
#ifdef PORT_SLAVE_SPRITES
            saturn_video_slave_stats.retargets++;
        } else {
            saturn_video_slave_stats.reuses++;
#endif
        }
        cmd_count = s_sprite_cmds;
        if (!s_display_on) {
            vdp2_scrn_display_set(
                VDP2_SCRN_NBG0_DISP | VDP2_SCRN_NBG1_DISP |
                VDP2_SCRN_NBG2_DISP | VDP2_SCRN_NBG3_DISP);
            s_display_on = true;
        }
    } else {
#ifdef PORT_SLAVE_SPRITES
        saturn_video_slave_stats.display_off++;
#endif
        s_sprite_cmds = 0u;
        memset(&s_cmdts[2], 0, sizeof(vdp1_cmdt_t));
        vdp1_cmdt_end_set(&s_cmdts[2]);
        stage_back_color(COLOR_RGB1555(1, 0, 0, 0));
        if (s_display_on) {
            vdp2_scrn_display_clear();
            s_display_on = false;
        }
    }
    s_last_cmds = cmd_count;
    saturn_video_convert_end_frt = cpu_frt_count_get();
    VIDEO_WAIT(vdp1_sync_wait());
#ifdef PORT_BENCH
    saturn_video_stats.ho_lines += video_line();
    if ((MEMORY_READ(16, VDP1(EDSR)) & VDP1_EDSR_CEF) == 0u) {
        saturn_video_stats.v1_busy++;
    }
#endif
    vdp1_sync_cmdt_put(s_cmdts, cmd_count, 0);
#if defined(PORT_SLAVE_SPRITES) && defined(BENCH_VERIFY)
    s_v1seq_cmds = cmd_count;
#endif
    s_v1_put_vblank = s_vblank_in;
    vdp1_sync_render();
    vdp1_sync();

    /* The queues and the registers go at the same VBlank. */
    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    s_commit_ready = true;
    vdp2_sync();
    cpu_intc_mask_set(mask);
#ifdef PORT_BENCH
    if (s_vblank_in != start_vblank) {
        saturn_video_stats.crossed++;
    }
    if (!start_in_vblank || !vdp2_tvmd_vblank_in() || s_vblank_in != start_vblank) {
        saturn_video_stats.in_display++;
    }
#endif
}

uint32_t saturn_video_frame_parts[4];

static uint32_t
digest_words(uint32_t digest, const volatile uint32_t *p, uint32_t words)
{
    for (uint32_t i = 0; i < words; i++) {
        digest = (digest ^ p[i]) * UINT32_C(16777619);
    }
    return digest;
}

VIDEO_COLD uint32_t
saturn_video_frame_digest(uint32_t digest)
{
    /* The command list as if it used store 0, so that the digest does not
     * depend on how many times the stores were switched. */
    const uint16_t back = s_list_store != 0u ? VDP1_SRCA_STEP : 0u;
    uint32_t part_cmds = UINT32_C(2166136261);
    digest = (digest ^ s_last_cmds) * UINT32_C(16777619);
    for (uint16_t i = 0u; i < s_last_cmds; i++) {
        vdp1_cmdt_t cmd;
        memcpy(&cmd, &s_cmdts_rd[i], sizeof(cmd));
        if (i >= 2u && i + 1u < s_last_cmds) {
            cmd.cmd_srca = (uint16_t)(cmd.cmd_srca - back);
        }
        /*
         * As words through memcpy (EXP-0098): read through a uint32_t
         * pointer, the 16-bit store above was a dead store under strict
         * aliasing and the compiler dropped it, so the digest depended on
         * the tile store after all.
         */
        uint32_t words[sizeof(vdp1_cmdt_t) / 4u];
        memcpy(words, &cmd, sizeof(words));
        digest = digest_words(digest, words, sizeof(words) / 4u);
        part_cmds = digest_words(part_cmds, words, sizeof(words) / 4u);
    }
    digest = digest_words(digest, (const volatile uint32_t *)(const void *)s_cram, 32u);
    const uint32_t maps = saturn_video_digest();
    digest ^= maps;
    /* EXP-0098: the parts on their own, for runs that differ. */
    saturn_video_frame_parts[0] = part_cmds;
    saturn_video_frame_parts[1] = digest_words(UINT32_C(2166136261),
        (const volatile uint32_t *)(const void *)s_cram, 32u);
    saturn_video_frame_parts[2] = maps;
    saturn_video_frame_parts[3] = digest_words(UINT32_C(2166136261), s_scroll_regs, 5u);
    return digest * UINT32_C(16777619);
}

VIDEO_COLD uint32_t
saturn_video_tile_mismatches(const md_vdp_t *vdp)
{
    const uint32_t *src = (const uint32_t *)(const void *)vdp->vram;
    const volatile uint32_t *b0 = (const volatile uint32_t *)B0_CHARS_ADDR;
    const volatile uint32_t *b1 = (const volatile uint32_t *)B1_CHARS_ADDR;
    const volatile uint32_t *v1 =
        (const volatile uint32_t *)VDP1_VRAM(VDP1_CHARS_BASE(s_v1_store));
    uint32_t bad = 0u;
    for (uint32_t i = 0; i < MD_VRAM_SIZE / 4u; i++) {
        const uint32_t v = src[i];
        bad += (b0[i] != v) + (b1[i] != v) + (v1[i] != v);
    }
    return bad;
}

VIDEO_COLD uint32_t
saturn_video_digest(void)
{
    /*
     * The shown maps and horizontal scroll: a uniform scroll is digested as
     * the line scroll table that would hold it, so the digest is the same as
     * with tables only (EXP-0022).
     */
    const plane_addrs_t *const a = &k_planes[s_plane_front];
    const plane_addrs_t *const ls = &k_planes[s_ls_front];
    const struct {
        uintptr_t addr;
        uint32_t bytes;
        uint16_t uniform;
        bool table;
    } regions[] = {
        { a->nbg0, 0x4000u, 0u, true }, { a->nbg2, 0x4000u, 0u, true },
        { ls->ls0, 224u * 4u, s_ls_sx_a, s_ls_on },
        { a->nbg1, 0x4000u, 0u, true }, { a->nbg3, 0x4000u, 0u, true },
        { ls->ls1, 224u * 4u, s_ls_sx_b, s_ls_on },
    };
    uint32_t digest = UINT32_C(2166136261);
    for (size_t r = 0; r < sizeof(regions) / sizeof(regions[0]); r++) {
        const volatile uint32_t *p = (const volatile uint32_t *)regions[r].addr;
        const uint32_t value = (uint32_t)regions[r].uniform << 16;
        for (uint32_t i = 0; i < regions[r].bytes / 4u; i++) {
            digest = (digest ^ (regions[r].table ? p[i] : value)) * UINT32_C(16777619);
        }
    }
    return digest;
}
