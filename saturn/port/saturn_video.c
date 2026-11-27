#include "saturn_video.h"

#include <yaul.h>
#include <string.h>

/* BENCH_SAMPLE=1 counts samples taken while the display is waited for apart
 * (sampler.h, EXP-0035). */
#ifdef BENCH_SAMPLE
#include "sampler.h"
#define VIDEO_WAIT(stmt) SAMPLER_WAITING(stmt)
#else
#define VIDEO_WAIT(stmt) stmt
#endif

enum {
    SCREEN_WIDTH = 320,
    SCREEN_HEIGHT = 224,
    MAX_VDP1_SPRITE_CMDS = 512,
    MAX_MD_SAT = 80,
};

/* Bank A0 (128 KiB): NBG0 64x64 map, NBG2 64x64 map, NBG0 H-line scroll */
#define NBG0_MAP_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A0, 0x00000UL)
#define NBG2_MAP_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A0, 0x04000UL)
#define NBG0_LS_ADDR  VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A0, 0x08000UL)

/* Bank A1 (128 KiB): NBG1 64x64 map, NBG3 64x64 map, NBG1 H-line scroll */
#define NBG1_MAP_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A1, 0x00000UL)
#define NBG3_MAP_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A1, 0x04000UL)
#define NBG1_LS_ADDR  VDP2_VRAM_ADDR(VDP2_VRAM_BANK_A1, 0x08000UL)

/* Bank B0 (128 KiB): 2048 tiles (64 KiB) + 1 blank tile for NBG0 & NBG2 */
#define B0_CHARS_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B0, 0x00000UL)
#define B0_BLANK_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B0, 0x10000UL)

/* Bank B1 (128 KiB): 2048 tiles (64 KiB) + 1 blank tile + backdrop color */
#define B1_CHARS_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x00000UL)
#define B1_BLANK_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x10000UL)
#define BACKDROP_ADDR VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL)

/* VDP1 VRAM: 64 KiB tile character store (2048 * 32 B) */
#define VDP1_CHARS_BASE (0x10000UL)

static vdp1_cmdt_t s_cmdts[MAX_VDP1_SPRITE_CMDS + 3] __aligned(32);
volatile uint16_t saturn_video_convert_end_frt;
static uint8_t s_sat_order[MAX_MD_SAT];
static uint8_t s_prev_reg[24];
static uint32_t s_map_dirty[64];
static bool s_has_map_dirty;
static bool s_nbg3_cleared;
static bool s_nbg3_has_win;
static bool s_force_full_sync;
static bool s_display_on;
static bool s_ls_uniform;
static uint16_t s_ls_sx_a;
static uint16_t s_ls_sx_b;
/* Commands in s_cmdts while it matches the sprite table; 0 when stale. */
static uint16_t s_sprite_cmds;
/* Commands given to the VDP1 by the last sync. */
static uint16_t s_last_cmds;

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

static uint32_t
pnd_2word(uint32_t char_addr, uint8_t pal, bool vflip, bool hflip)
{
    return VDP2_SCRN_PND_CONFIG_8(0,
        char_addr,
        VDP2_CRAM_MODE_0_OFFSET(0, pal, 0),
        vflip ? 1u : 0u,
        hflip ? 1u : 0u,
        0u,
        0u);
}

static void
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

void
saturn_video_init(void)
{
    const vdp2_vram_ctl_t vram_ctl = {
        .coefficient_table = VDP2_VRAM_CTL_COEFFICIENT_TABLE_VRAM,
        .vram_mode = VDP2_VRAM_CTL_MODE_PART_BANK_BOTH,
    };
    const vdp2_vram_cycp_t cycp = {
        .pt = {
            /* A0: NBG0 (T0..T1) and NBG2 (T2..T3) 2-word PND reads */
            {
                .t0 = VDP2_VRAM_CYCP_PNDR_NBG0,
                .t1 = VDP2_VRAM_CYCP_PNDR_NBG0,
                .t2 = VDP2_VRAM_CYCP_PNDR_NBG2,
                .t3 = VDP2_VRAM_CYCP_PNDR_NBG2,
                .t4 = VDP2_VRAM_CYCP_NO_ACCESS,
                .t5 = VDP2_VRAM_CYCP_NO_ACCESS,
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

    /* Zero out VDP2 tile & blank regions before enabling screens. */
    memset((void *)B0_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)B1_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)VDP1_VRAM(VDP1_CHARS_BASE), 0, 0x10000UL);

    configure_nbg_plane(VDP2_SCRN_NBG0, NBG0_MAP_ADDR, B0_CHARS_ADDR);
    configure_nbg_plane(VDP2_SCRN_NBG1, NBG1_MAP_ADDR, B1_CHARS_ADDR);
    configure_nbg_plane(VDP2_SCRN_NBG2, NBG2_MAP_ADDR, B0_CHARS_ADDR);
    configure_nbg_plane(VDP2_SCRN_NBG3, NBG3_MAP_ADDR, B1_CHARS_ADDR);

    const vdp2_scrn_ls_format_t ls0 = {
        .scroll_screen = VDP2_SCRN_NBG0,
        .table = NBG0_LS_ADDR,
        .interval = 0,
        .enable = VDP2_SCRN_LS_HORZ,
    };
    const vdp2_scrn_ls_format_t ls1 = {
        .scroll_screen = VDP2_SCRN_NBG1,
        .table = NBG1_LS_ADDR,
        .interval = 0,
        .enable = VDP2_SCRN_LS_HORZ,
    };
    vdp2_scrn_ls_set(&ls0);
    vdp2_scrn_ls_set(&ls1);

    vdp2_scrn_priority_set(VDP2_SCRN_NBG1, 1);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG0, 2);
    vdp2_sprite_priority_set(0, 3);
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

    memset(s_prev_reg, 0, sizeof(s_prev_reg));
    memset(s_map_dirty, 0, sizeof(s_map_dirty));
    s_has_map_dirty = false;
    s_nbg3_cleared = false;
    s_nbg3_has_win = false;
    s_force_full_sync = true;
    s_display_on = false;
    s_ls_uniform = false;
    s_ls_sx_a = 0u;
    s_ls_sx_b = 0u;
    s_sprite_cmds = 0u;
    vdp2_scrn_display_clear();
    vdp2_tvmd_display_set();
}

#ifdef BENCH_CCR_MATRIX
void
saturn_video_reset(void)
{
    vdp1_sync_wait();
    memset((void *)B0_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)B1_CHARS_ADDR, 0, 0x10020UL);
    memset((void *)VDP1_VRAM(VDP1_CHARS_BASE), 0, 0x10000UL);
    memset(s_prev_reg, 0, sizeof(s_prev_reg));
    memset(s_map_dirty, 0, sizeof(s_map_dirty));
    s_has_map_dirty = false;
    s_nbg3_cleared = false;
    s_nbg3_has_win = false;
    s_force_full_sync = true;
    s_display_on = false;
    s_ls_uniform = false;
    s_ls_sx_a = 0u;
    s_ls_sx_b = 0u;
    s_sprite_cmds = 0u;
    s_last_cmds = 0u;
    vdp2_scrn_display_clear();
}
#endif

static void
sync_cram(md_vdp_t *vdp)
{
    volatile uint16_t *const cram_dst = (volatile uint16_t *)VDP2_CRAM_ADDR(0);
    for (uint32_t i = 0u; i < 64u; i++) {
        cram_dst[i] = md_cram_to_rgb1555(vdp->cram[i]).raw;
    }
    if (vdp->reg[1] & 0x40u) {
        const uint8_t bg_idx = vdp->reg[7] & 0x3Fu;
        vdp2_scrn_back_color_set(BACKDROP_ADDR, md_cram_to_rgb1555(vdp->cram[bg_idx]));
    }
    vdp->cram_dirty = false;
}

static void
sync_dirty_tiles(md_vdp_t *vdp)
{
    for (uint32_t word_idx = 0u; word_idx < 64u; word_idx++) {
        uint32_t mask = vdp->dirty_tiles[word_idx];
        if (mask == 0u) {
            continue;
        }
        s_map_dirty[word_idx] |= mask;
        s_has_map_dirty = true;
        vdp->dirty_tiles[word_idx] = 0u;
        for (uint32_t bit = 0u; mask != 0u; bit++, mask >>= 1) {
            if ((mask & 1u) == 0u) {
                continue;
            }
            const uint32_t tile_idx = (word_idx << 5) | bit;
            const uint32_t byte_off = tile_idx << 5;
            const uint32_t *src = (const uint32_t *)(const void *)(vdp->vram + byte_off);
            volatile uint32_t *b0 = (volatile uint32_t *)(B0_CHARS_ADDR + byte_off);
            volatile uint32_t *b1 = (volatile uint32_t *)(B1_CHARS_ADDR + byte_off);
            volatile uint32_t *v1 =
                (volatile uint32_t *)VDP1_VRAM(VDP1_CHARS_BASE + byte_off);
            for (uint32_t w = 0u; w < 8u; w++) {
                const uint32_t v = src[w];
                b0[w] = v;
                b1[w] = v;
                v1[w] = v;
            }
        }
    }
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

/* Write one plane A or B entry to every Saturn map cell it covers (EXP-0022). */
static inline void
put_plane_entry(const md_vdp_t *vdp, bool plane_a, uint16_t base, uint16_t md_index,
    uint16_t plane_w, uint16_t plane_h, uint32_t blank)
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
        (entry & 0x1000u) != 0u,
        (entry & 0x0800u) != 0u);
    volatile uint32_t *const nbg0 = (volatile uint32_t *)NBG0_MAP_ADDR;
    volatile uint32_t *const nbg1 = (volatile uint32_t *)NBG1_MAP_ADDR;
    volatile uint32_t *const nbg2 = (volatile uint32_t *)NBG2_MAP_ADDR;
    for (uint16_t cy = md_cy; cy < 64u; cy = (uint16_t)(cy + plane_h)) {
        for (uint16_t cx = md_cx; cx < 64u; cx = (uint16_t)(cx + plane_w)) {
            const uint16_t idx = (uint16_t)((cy << 6) | cx);
            if (!plane_a) {
                nbg1[idx] = pnd;
            } else if (entry & 0x8000u) {
                nbg0[idx] = blank;
                nbg2[idx] = pnd;
            } else {
                nbg0[idx] = pnd;
                nbg2[idx] = blank;
            }
        }
    }
}

/* Convert only the plane entries in VRAM chunks written since the last frame. */
static void
update_plane_dirty(const md_vdp_t *vdp, const uint32_t dirty[64], bool plane_a,
    uint16_t base, uint16_t plane_w, uint16_t plane_h, uint32_t blank)
{
    const uint32_t bytes = (uint32_t)plane_w * plane_h * 2u;
    const uint32_t first = (uint32_t)base >> 5;
    const uint32_t last = ((uint32_t)base + bytes - 1u) >> 5;
    for (uint32_t chunk = first; chunk <= last; chunk++) {
        if (!tile_dirty(dirty, chunk & 2047u)) {
            continue;
        }
        for (uint32_t off = chunk << 5; off < (chunk << 5) + 32u; off += 2u) {
            if (off < base || off >= (uint32_t)base + bytes) {
                continue;
            }
            put_plane_entry(vdp, plane_a, base, (uint16_t)((off - base) >> 1),
                plane_w, plane_h, blank);
        }
    }
}

static void
sync_nametables_and_scroll(const md_vdp_t *vdp, const uint32_t dirty[64], bool force_full)
{
    const bool h40 = (vdp->reg[12] & 0x01u) != 0u;
    const uint16_t ntab = md_vdp_ntab(vdp);
    const uint16_t ntbb = md_vdp_ntbb(vdp);
    const uint16_t ntwb = md_vdp_ntwb(vdp);
    const uint16_t hscb = md_vdp_hscb(vdp);

    uint16_t plane_w = plane_cells(vdp->reg[16]);
    uint16_t plane_h = plane_cells((uint8_t)(vdp->reg[16] >> 4));
    if (plane_w == 128u && plane_h > 32u) {
        plane_h = 32u;
    } else if (plane_w == 64u && plane_h == 128u) {
        plane_h = 64u;
    }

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
    const bool dirty_w = !update_w && range_dirty(dirty, ntwb, win_scan_bytes);
    const bool update_hs = force_full
        || (vdp->reg[11] != s_prev_reg[11])
        || (vdp->reg[12] != s_prev_reg[12])
        || (vdp->reg[13] != s_prev_reg[13])
        || (vdp->reg[16] != s_prev_reg[16])
        || range_dirty(dirty, hscb, 1024u);

    volatile uint32_t *const nbg0 = (volatile uint32_t *)NBG0_MAP_ADDR;
    volatile uint32_t *const nbg1 = (volatile uint32_t *)NBG1_MAP_ADDR;
    volatile uint32_t *const nbg2 = (volatile uint32_t *)NBG2_MAP_ADDR;
    volatile uint32_t *const nbg3 = (volatile uint32_t *)NBG3_MAP_ADDR;

    const uint32_t blank_b0 = pnd_2word(B0_BLANK_ADDR, 0u, false, false);
    const uint32_t blank_b1 = pnd_2word(B1_BLANK_ADDR, 0u, false, false);

    if (!update_b && range_dirty(dirty, ntbb, plane_bytes)) {
        update_plane_dirty(vdp, dirty, false, ntbb, plane_w, plane_h, blank_b1);
    }
    if (!update_a && range_dirty(dirty, ntab, plane_bytes)) {
        update_plane_dirty(vdp, dirty, true, ntab, plane_w, plane_h, blank_b0);
    }

    const uint16_t tile_rows = plane_h < 64u ? plane_h : 64u;
    const uint16_t tile_cols = plane_w < 64u ? plane_w : 64u;

    if (update_b) {
        for (uint16_t md_cy = 0u; md_cy < tile_rows; md_cy++) {
            const uint16_t row_off = (uint16_t)(md_cy * plane_w);
            for (uint16_t md_cx = 0u; md_cx < tile_cols; md_cx++) {
                const uint16_t md_off = (uint16_t)((row_off + md_cx) << 1);
                const uint16_t b_entry = read_vram_word(vdp, (uint16_t)(ntbb + md_off));
                const uint32_t b_pnd = pnd_2word(
                    B1_CHARS_ADDR + ((uint32_t)(b_entry & 0x07FFu) << 5),
                    (uint8_t)((b_entry >> 13) & 0x03u),
                    (b_entry & 0x1000u) != 0u,
                    (b_entry & 0x0800u) != 0u);
                for (uint16_t cy = md_cy; cy < 64u; cy = (uint16_t)(cy + plane_h)) {
                    const uint16_t dst_row = (uint16_t)(cy << 6);
                    for (uint16_t cx = md_cx; cx < 64u; cx = (uint16_t)(cx + plane_w)) {
                        nbg1[dst_row | cx] = b_pnd;
                    }
                }
            }
        }
    }

    if (update_a) {
        for (uint16_t md_cy = 0u; md_cy < tile_rows; md_cy++) {
            const uint16_t row_off = (uint16_t)(md_cy * plane_w);
            for (uint16_t md_cx = 0u; md_cx < tile_cols; md_cx++) {
                const uint16_t md_off = (uint16_t)((row_off + md_cx) << 1);
                const uint16_t a_entry = read_vram_word(vdp, (uint16_t)(ntab + md_off));
                const uint32_t a_pnd = pnd_2word(
                    B0_CHARS_ADDR + ((uint32_t)(a_entry & 0x07FFu) << 5),
                    (uint8_t)((a_entry >> 13) & 0x03u),
                    (a_entry & 0x1000u) != 0u,
                    (a_entry & 0x0800u) != 0u);
                const uint32_t p0 = (a_entry & 0x8000u) ? blank_b0 : a_pnd;
                const uint32_t p2 = (a_entry & 0x8000u) ? a_pnd : blank_b0;
                for (uint16_t cy = md_cy; cy < 64u; cy = (uint16_t)(cy + plane_h)) {
                    const uint16_t dst_row = (uint16_t)(cy << 6);
                    for (uint16_t cx = md_cx; cx < 64u; cx = (uint16_t)(cx + plane_w)) {
                        const uint16_t dst_idx = (uint16_t)(dst_row | cx);
                        nbg0[dst_idx] = p0;
                        nbg2[dst_idx] = p2;
                    }
                }
            }
        }
    }

    if (dirty_w) {
        /* Only cells inside the window show plane W entries; others stay blank. */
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
                nbg3[(cy << 6) | cx] = pnd_2word(
                    B1_CHARS_ADDR + ((uint32_t)(w_entry & 0x07FFu) << 5),
                    (uint8_t)((w_entry >> 13) & 0x03u),
                    (w_entry & 0x1000u) != 0u,
                    (w_entry & 0x0800u) != 0u);
            }
        }
    }

    if (update_w) {
        const bool has_win = win_down || win_vp != 0u || win_right || win_hp != 0u;
#ifndef SATURN_VIDEO_FULL_SYNC
        if (!s_nbg3_cleared || has_win || s_nbg3_has_win) {
            const uint16_t rows = s_nbg3_cleared ? 28u : 64u;
#else
        {
            const uint16_t rows = 64u;
#endif
            for (uint16_t cy = 0u; cy < rows; cy++) {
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
                            (w_entry & 0x1000u) != 0u,
                            (w_entry & 0x0800u) != 0u);
                    } else {
                        nbg3[dst_idx] = blank_b1;
                    }
                }
            }
            s_nbg3_cleared = true;
            s_nbg3_has_win = has_win;
        }
    }

    const uint16_t mask_x = (uint16_t)(plane_w * 8u - 1u);
    const uint16_t mask_y = (uint16_t)(plane_h * 8u - 1u);
    const uint16_t hsa0 = read_vram_word(vdp, hscb) & 0x03FFu;
    const uint16_t row0_a = (uint16_t)((0u - hsa0) & mask_x);

    if (update_hs) {
        const uint8_t hscroll_mode = vdp->reg[11] & 0x03u;
        volatile fix16_t *const ls0 = (volatile fix16_t *)NBG0_LS_ADDR;
        volatile fix16_t *const ls1 = (volatile fix16_t *)NBG1_LS_ADDR;

        if (hscroll_mode == 0u) {
            const uint16_t sx_a = row0_a;
            const uint16_t hsb0 = read_vram_word(vdp, (uint16_t)(hscb + 2u)) & 0x03FFu;
            const uint16_t sx_b = (uint16_t)((0u - hsb0) & mask_x);
            if (force_full || !s_ls_uniform || sx_a != s_ls_sx_a || sx_b != s_ls_sx_b) {
                const fix16_t va = (fix16_t)((uint32_t)sx_a << 16);
                const fix16_t vb = (fix16_t)((uint32_t)sx_b << 16);
                for (uint16_t y = 0u; y < SCREEN_HEIGHT; y++) {
                    ls0[y] = va;
                }
                for (uint16_t y = 0u; y < SCREEN_HEIGHT; y++) {
                    ls1[y] = vb;
                }
                s_ls_uniform = true;
                s_ls_sx_a = sx_a;
                s_ls_sx_b = sx_b;
            }
        } else if (hscroll_mode == 2u) {
            s_ls_uniform = false;
            for (uint16_t cell = 0u; cell < SCREEN_HEIGHT; cell = (uint16_t)(cell + 8u)) {
                const uint16_t hsa = read_vram_word(vdp, (uint16_t)(hscb + cell * 4u)) & 0x03FFu;
                const uint16_t hsb = read_vram_word(vdp, (uint16_t)(hscb + cell * 4u + 2u)) & 0x03FFu;
                const fix16_t va = (fix16_t)((uint32_t)((0u - hsa) & mask_x) << 16);
                const fix16_t vb = (fix16_t)((uint32_t)((0u - hsb) & mask_x) << 16);
                for (uint16_t dy = 0u; dy < 8u; dy++) {
                    ls0[cell + dy] = va;
                    ls1[cell + dy] = vb;
                }
            }
        } else {
            s_ls_uniform = false;
            for (uint16_t y = 0u; y < SCREEN_HEIGHT; y++) {
                const uint16_t h_row = (hscroll_mode == 1u) ? (y & 7u) : y;
                const uint16_t hsa = read_vram_word(vdp, (uint16_t)(hscb + h_row * 4u)) & 0x03FFu;
                const uint16_t hsb = read_vram_word(vdp, (uint16_t)(hscb + h_row * 4u + 2u)) & 0x03FFu;
                const uint16_t sx_a = (uint16_t)((0u - hsa) & mask_x);
                const uint16_t sx_b = (uint16_t)((0u - hsb) & mask_x);
                ls0[y] = (fix16_t)((uint32_t)sx_a << 16);
                ls1[y] = (fix16_t)((uint32_t)sx_b << 16);
            }
        }
    }

    const uint16_t vs_a = vdp->vsram[0] & mask_y;
    const uint16_t vs_b = vdp->vsram[1] & mask_y;
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG0, (fix16_t)((uint32_t)vs_a << 16));
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG1, (fix16_t)((uint32_t)vs_b << 16));
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG2, (fix16_t)((uint32_t)row0_a << 16));
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG2, (fix16_t)((uint32_t)vs_a << 16));

    memcpy(s_prev_reg, vdp->reg, sizeof(s_prev_reg));
}

static uint16_t
build_vdp1_sprites(const md_vdp_t *vdp)
{
    const bool h40 = (vdp->reg[12] & 0x01u) != 0u;
    const uint16_t max_sat = h40 ? 80u : 64u;
    const uint16_t satb = md_vdp_satb(vdp);

    bool visited[MAX_MD_SAT];
    memset(visited, 0, sizeof(visited));

    uint16_t sat_count = 0u;
    uint16_t idx = 0u;
    while (sat_count < max_sat && !visited[idx]) {
        visited[idx] = true;
        s_sat_order[sat_count++] = (uint8_t)idx;
        const uint16_t w1 = vdp->sat[idx * 4u + 1u];
        const uint16_t next_link = w1 & 0x007Fu;
        if (next_link == 0u || next_link >= max_sat) {
            break;
        }
        idx = next_link;
    }

    uint16_t cmd_idx = 2u;
    const vdp1_cmdt_draw_mode_t mode = {
        .bits.color_mode = CMDT_PMOD_CM_COLOR_BANK_16_COLORS,
        .bits.end_code_disable = true,
    };
    vdp1_cmdt_t base_cmd = { 0 };
    vdp1_cmdt_normal_sprite_set(&base_cmd);
    vdp1_cmdt_param_draw_mode_set(&base_cmd, mode);

    /* Emit Mega Drive SAT back-to-front so sprite 0 draws last (on top). */
    for (int32_t s = (int32_t)sat_count - 1; s >= 0; s--) {
        const uint16_t sat_i = s_sat_order[s];
        const uint16_t entry_addr = (uint16_t)(satb + sat_i * 8u);
        const uint16_t w0 = vdp->sat[sat_i * 4u + 0u];
        const uint16_t w1 = vdp->sat[sat_i * 4u + 1u];
        const uint16_t w2 = read_vram_word(vdp, (uint16_t)(entry_addr + 4u));
        const uint16_t w3 = read_vram_word(vdp, (uint16_t)(entry_addr + 6u));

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
        const bool prio = (w2 & 0x8000u) != 0u;
        const uint8_t pal = (uint8_t)((w2 >> 13) & 0x03u);
        const bool vflip = (w2 & 0x1000u) != 0u;
        const bool hflip = (w2 & 0x0800u) != 0u;
        const uint16_t base_tile = w2 & 0x07FFu;

        vdp1_cmdt_color_bank_t cb = { .raw = 0u };
        cb.type_0.data.pr = prio ? 1u : 0u;
        cb.type_0.data.cc = 0u;
        cb.type_0.data.dc = (uint16_t)(pal << 4);

        vdp1_cmdt_t sp_cmd = base_cmd;
        vdp1_cmdt_param_color_mode0_set(&sp_cmd, cb);
        vdp1_cmdt_param_horizontal_flip_set(&sp_cmd, hflip);
        vdp1_cmdt_param_vertical_flip_set(&sp_cmd, vflip);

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
                vdp1_cmdt_param_size_set(&sp_cmd, 8u, (uint16_t)(v_cells * 8u));
                vdp1_cmdt_param_char_base_set(
                    &sp_cmd, VDP1_VRAM(VDP1_CHARS_BASE + ((uint32_t)col_tile << 5)));
                sp_cmd.cmd_xa = cx;
                sp_cmd.cmd_ya = sy0;
                s_cmdts[cmd_idx++] = sp_cmd;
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

                vdp1_cmdt_param_size_set(&sp_cmd, 8u, 8u);
                vdp1_cmdt_param_char_base_set(
                    &sp_cmd, VDP1_VRAM(VDP1_CHARS_BASE + ((uint32_t)tile << 5)));
                sp_cmd.cmd_xa = cx;
                sp_cmd.cmd_ya = cy;
                s_cmdts[cmd_idx++] = sp_cmd;
            }
        }
    }

    vdp1_cmdt_t end_cmd = { 0 };
    vdp1_cmdt_end_set(&end_cmd);
    s_cmdts[cmd_idx] = end_cmd;
    return (uint16_t)(cmd_idx + 1u);
}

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
    if (vdp->cram_dirty) {
        sync_cram(vdp);
    }
    sync_dirty_tiles(vdp);

    const bool disp = (vdp->reg[1] & 0x40u) != 0u;
    uint16_t cmd_count = 3u;

    if (disp) {
        if (!s_display_on || (vdp->reg[7] != s_prev_reg[7])) {
            const uint8_t bg_idx = vdp->reg[7] & 0x3Fu;
            vdp2_scrn_back_color_set(BACKDROP_ADDR, md_cram_to_rgb1555(vdp->cram[bg_idx]));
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
        const bool sprites_stale = force_full || s_sprite_cmds == 0u || vdp->sat_dirty ||
            vdp->reg[5] != s_prev_reg[5] || vdp->reg[12] != s_prev_reg[12];
        sync_nametables_and_scroll(vdp, s_map_dirty, force_full);
        if (s_has_map_dirty) {
            memset(s_map_dirty, 0, sizeof(s_map_dirty));
            s_has_map_dirty = false;
        }
        if (sprites_stale) {
            s_sprite_cmds = build_vdp1_sprites(vdp);
            vdp->sat_dirty = false;
        }
        cmd_count = s_sprite_cmds;
        if (!s_display_on) {
            vdp2_scrn_display_set(
                VDP2_SCRN_NBG0_DISP | VDP2_SCRN_NBG1_DISP |
                VDP2_SCRN_NBG2_DISP | VDP2_SCRN_NBG3_DISP);
            s_display_on = true;
        }
    } else {
        s_sprite_cmds = 0u;
        memset(&s_cmdts[2], 0, sizeof(vdp1_cmdt_t));
        vdp1_cmdt_end_set(&s_cmdts[2]);
        vdp2_scrn_back_color_set(BACKDROP_ADDR, COLOR_RGB1555(1, 0, 0, 0));
        if (s_display_on) {
            vdp2_scrn_display_clear();
            s_display_on = false;
        }
    }

    s_last_cmds = cmd_count;
    saturn_video_convert_end_frt = cpu_frt_count_get();
    VIDEO_WAIT(vdp1_sync_wait());
    vdp1_sync_cmdt_put(s_cmdts, cmd_count, 0);
    vdp1_sync_render();
    vdp1_sync();

    vdp2_sync();
}

static uint32_t
digest_words(uint32_t digest, const volatile uint32_t *p, uint32_t words)
{
    for (uint32_t i = 0; i < words; i++) {
        digest = (digest ^ p[i]) * UINT32_C(16777619);
    }
    return digest;
}

uint32_t
saturn_video_frame_digest(uint32_t digest)
{
    digest = (digest ^ s_last_cmds) * UINT32_C(16777619);
    digest = digest_words(digest, (const volatile uint32_t *)(const void *)s_cmdts,
        (uint32_t)s_last_cmds * (sizeof(vdp1_cmdt_t) / 4u));
    digest = digest_words(digest, (const volatile uint32_t *)VDP2_CRAM_ADDR(0), 32u);
    digest ^= saturn_video_digest();
    return digest * UINT32_C(16777619);
}

uint32_t
saturn_video_tile_mismatches(const md_vdp_t *vdp)
{
    const uint32_t *src = (const uint32_t *)(const void *)vdp->vram;
    const volatile uint32_t *b0 = (const volatile uint32_t *)B0_CHARS_ADDR;
    const volatile uint32_t *b1 = (const volatile uint32_t *)B1_CHARS_ADDR;
    const volatile uint32_t *v1 = (const volatile uint32_t *)VDP1_VRAM(VDP1_CHARS_BASE);
    uint32_t bad = 0u;
    for (uint32_t i = 0; i < MD_VRAM_SIZE / 4u; i++) {
        const uint32_t v = src[i];
        bad += (b0[i] != v) + (b1[i] != v) + (v1[i] != v);
    }
    return bad;
}

uint32_t
saturn_video_digest(void)
{
    static const struct {
        uintptr_t addr;
        uint32_t bytes;
    } k_regions[] = {
        { NBG0_MAP_ADDR, 0x4000u }, { NBG2_MAP_ADDR, 0x4000u }, { NBG0_LS_ADDR, 224u * 4u },
        { NBG1_MAP_ADDR, 0x4000u }, { NBG3_MAP_ADDR, 0x4000u }, { NBG1_LS_ADDR, 224u * 4u },
    };
    uint32_t digest = UINT32_C(2166136261);
    for (size_t r = 0; r < sizeof(k_regions) / sizeof(k_regions[0]); r++) {
        const volatile uint32_t *p = (const volatile uint32_t *)k_regions[r].addr;
        for (uint32_t i = 0; i < k_regions[r].bytes / 4u; i++) {
            digest = (digest ^ p[i]) * UINT32_C(16777619);
        }
    }
    return digest;
}
