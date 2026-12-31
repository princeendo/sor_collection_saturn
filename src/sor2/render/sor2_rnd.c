/*
 * SoR2's Saturn renderer (sor2_rnd.h). VDP2 layout, cycle patterns and the
 * VDP1 character stores follow the hybrid port's seed
 * (saturn/port/saturn_video.c, EXP-0064 to EXP-0100), without its emulated
 * VDP: the input here is the port decoder's events.
 */
#include "sor2_rnd.h"

#include <string.h>

#include <yaul.h>

#include "sat_video.h"
#include "sor2_draw.h"

#ifndef SOR2_RND_MUTANT
#define SOR2_RND_MUTANT 0
#endif

#define RND_COLD __attribute__((noinline, optimize("Os")))

enum {
    WIDTH = 320,
    HEIGHT = 224,
    MAX_CMDS = 512, /* sprite commands */
    MAP_CELLS = 4096, /* a plane's cells at most (64 x 64, 128 x 32) */
    MAP_WORDS = MAP_CELLS / 32,
    TILES = 2048,
};

/*
 * VDP2 VRAM:
 *   A0  NBG0 (plane A) maps 0x00000 / 0x10000, NBG2 (window) maps 0x04000 /
 *       0x14000, NBG0 line scroll tables 0x08000 / 0x08400, NBG0 vertical
 *       cell scroll tables 0x08800 / 0x08C00
 *   A1  NBG1 (plane B, also NBG3) maps 0x00000 / 0x10000, NBG1 line scroll
 *       tables 0x08000 / 0x08400
 *   B0  characters for NBG0 and NBG2 (64 KiB, the Genesis tiles as they are)
 *   B1  characters for NBG1 and NBG3; sat_video's backdrop at 0x1FFFE
 * A map copy is one 64 x 64 page of 2-word pattern names (16 KiB). Every
 * NBG's four planes are that page, so a 32-row Genesis plane wraps only if
 * its rows are repeated in the page's lower half. They are written there
 * only where the screen can show them (dup_need): with the vertical scroll
 * at 0 (most of Stage 1) a 32-row plane is written once.
 */
#define A0(off) VDP2_VRAM_ADDR(0, (off))
#define A1(off) VDP2_VRAM_ADDR(1, (off))
#define B0_CHARS VDP2_VRAM_ADDR(2, 0x00000UL)
#define B1_CHARS VDP2_VRAM_ADDR(3, 0x00000UL)
#define MAP_A(c) A0((c) != 0u ? 0x10000UL : 0x00000UL)
#define MAP_W(c) A0((c) != 0u ? 0x14000UL : 0x04000UL)
#define MAP_B(c) A1((c) != 0u ? 0x10000UL : 0x00000UL)
#define LS_A(c) A0((c) != 0u ? 0x08400UL : 0x08000UL)
#define LS_B(c) A1((c) != 0u ? 0x08400UL : 0x08000UL)
#define VCS_A(c) A0((c) != 0u ? 0x08C00UL : 0x08800UL)
#ifdef SOR1_RENDER
/* Planes 128 cells wide (SoR1's attract screens): each map of plane A or B has a second
 * page for cells 64 to 127 this far on, planes B and D of its screen. */
#define WIDE 0x0C000UL
#endif

/* VDP1 VRAM: two 64 KiB character stores; SOR1_RENDER uses the first alone. */
#define V1_STORE(s) ((s) != 0u ? 0x20000UL : 0x10000UL)
#define VDP1_EDSR_CEF 0x0002u

/* Planes tracked for changes. */
enum { PA = 0, PB, PW, PLANES };

/* --- state --------------------------------------------------------------- */

/* A 16-bit view of byte arrays (s_vram, the decoder's run). */
typedef uint16_t __attribute__((may_alias)) rnd_word_t;

static uint8_t s_vram[0x10000] __attribute__((aligned(4))); /* the Genesis VRAM */
static uint8_t s_reg[24];
static uint16_t s_md_cram[64];
static uint16_t s_vsram[40];

static uint32_t s_tile_dirty[TILES / 32];
static uint32_t s_tile_count;
static bool s_tiles_all;            /* a table moved: reclassify every tile */
static uint32_t s_pend[PLANES][2][MAP_WORDS]; /* cells each map copy lacks */
static uint32_t s_pend_n[PLANES][2];
static bool s_full[2];              /* a map copy needs a whole rebuild */
static uint32_t s_dup_have[2][2];   /* [PA or PB][copy]: bit j, row j also at page row 32 + j */
static uint8_t s_map_front;
static bool s_sat_dirty, s_hs_dirty, s_vs_dirty, s_regs_dirty;
static uint64_t s_cram_dirty;

/* Ranges of the tables, from the registers (refreshed by set_layout). */
typedef struct {
    uint32_t lo, hi;
} range_t;
static range_t s_rng[5]; /* SAT, HS, A, B, W (W: the rows that can show) */
static uint16_t s_plane_w, s_plane_h, s_win_w;
static uint32_t s_win_base;

/* Output. */
static uint16_t s_cram_rgb[64] __attribute__((aligned(4)));
static vdp1_cmdt_t s_cmdts[MAX_CMDS + 3 + 80] __attribute__((aligned(32))); /* + the pause menu */
static uint16_t s_cmd_count;
static sor2_sprite_words_t s_words;
static uint8_t s_v1_store, s_list_store;
static bool s_v1_both; /* after a reset: the first tiles go to both stores */
static uint32_t s_v1_lacks[2][TILES / 32];
static uint32_t s_v1_put_vblank;
static uint8_t s_ls_front;
static bool s_ls_on;
static uint8_t s_vcs_front;
static bool s_vcs_on;
static uint16_t s_disp_mask = 0xFFFFu;
static bool s_display;
static sor2_rnd_stats_t s_stats;

/* Saved VDP2 registers for each map copy and line scroll state. */
enum { MAP_REGS = 9, LS_REGS = 5 };
#ifdef SOR1_RENDER
static uint16_t s_map_regs[4][MAP_REGS]; /* [copy], [2 + copy] with planes 128 cells wide */
#else
static uint16_t s_map_regs[2][MAP_REGS];
#endif
static uint16_t s_ls_regs[2][2][LS_REGS];

static const uint32_t k_bit[32] = {
    0x00000001u, 0x00000002u, 0x00000004u, 0x00000008u, 0x00000010u, 0x00000020u, 0x00000040u, 0x00000080u,
    0x00000100u, 0x00000200u, 0x00000400u, 0x00000800u, 0x00001000u, 0x00002000u, 0x00004000u, 0x00008000u,
    0x00010000u, 0x00020000u, 0x00040000u, 0x00080000u, 0x00100000u, 0x00200000u, 0x00400000u, 0x00800000u,
    0x01000000u, 0x02000000u, 0x04000000u, 0x08000000u, 0x10000000u, 0x20000000u, 0x40000000u, 0x80000000u,
};

/* 3-bit Genesis channel to 5-bit (saturn_video.c's k_3to5). */
static const uint8_t k_3to5[8] = { 0u, 4u, 9u, 13u, 18u, 22u, 27u, 31u };

static inline uint16_t rgb_of(uint16_t c) {
    return (uint16_t)(0x8000u | (uint16_t)k_3to5[(c >> 9) & 7u] << 10 | (uint16_t)k_3to5[(c >> 5) & 7u] << 5 |
                      k_3to5[(c >> 1) & 7u]);
}

static inline uint16_t vram_word(uint32_t a) {
    return (uint16_t)((uint16_t)s_vram[a & 0xFFFEu] << 8 | s_vram[(a & 0xFFFEu) + 1u]);
}

/* --- layout -------------------------------------------------------------- */

static uint16_t cells_of(uint8_t code) {
    static const uint8_t k[4] = { 32u, 64u, 32u, 128u };
    return k[code & 3u];
}

static void set_layout(void) {
    const bool h40 = (s_reg[12] & 0x01u) != 0u;
    uint16_t w = cells_of(s_reg[16]);
    uint16_t h = cells_of((uint8_t)(s_reg[16] >> 4));
    if (w == 128u && h > 32u) {
        h = 32u;
    } else if (w == 64u && h == 128u) {
        h = 64u;
    }
    s_plane_w = w;
    s_plane_h = h;
    s_win_w = h40 ? 64u : 32u;
    const uint32_t plane = (uint32_t)w * h * 2u;
    const uint32_t sat = (uint32_t)(s_reg[5] & (h40 ? 0x7Eu : 0x7Fu)) << 9;
    const uint32_t hs = (uint32_t)(s_reg[13] & 0x3Fu) << 10;
    const uint32_t a = (uint32_t)(s_reg[2] & 0x38u) << 10;
    const uint32_t b = (uint32_t)(s_reg[4] & 0x07u) << 13;
    const uint32_t wb = (uint32_t)(s_reg[3] & (h40 ? 0x3Cu : 0x3Eu)) << 10;
    s_win_base = wb;
    /* The window rows that can show: its band of rows, or all 28 when
     * there is a band of columns. */
    const bool down = (s_reg[18] & 0x80u) != 0u;
    const uint32_t vp = s_reg[18] & 0x1Fu;
    const bool cols = (s_reg[17] & 0x80u) != 0u || (s_reg[17] & 0x1Fu) != 0u;
    uint32_t r0 = 0u, r1 = 0u;
    if (cols) {
        r1 = 28u;
    } else if (down) {
        r0 = vp < 28u ? vp : 28u;
        r1 = 28u;
    } else {
        r1 = vp < 28u ? vp : 28u;
    }
    const range_t k[5] = {
        { sat, sat + (h40 ? 640u : 512u) },
        { hs, hs + 1024u },
        { a, a + plane },
        { b, b + plane },
        { wb + r0 * s_win_w * 2u, wb + r1 * s_win_w * 2u },
    };
    for (unsigned i = 0; i < 5u; i++) {
        s_rng[i].lo = k[i].lo;
        s_rng[i].hi = k[i].hi < 0x10000u ? k[i].hi : 0x10000u;
    }
}

/* --- events -------------------------------------------------------------- */

/*
 * Whether `a` is in a table the picture uses (the sprite table, the line
 * scroll table, planes A and B, the window rows that can show); *end is
 * where that answer stops. Everything else may hold tiles: the game keeps
 * sprite patterns in the window's unseen rows (the shadows' tiles at $D680 in Stage 1),
 * which the port decoder's classification counts as the window.
 */
static bool in_table(uint32_t a, uint32_t *end) {
    uint32_t stop = 0x10000u;
    for (unsigned i = 0; i < 5u; i++) {
        if (a >= s_rng[i].lo && a < s_rng[i].hi) {
            *end = s_rng[i].hi;
            return true;
        }
        if (s_rng[i].lo > a && s_rng[i].lo < stop && s_rng[i].hi > s_rng[i].lo) stop = s_rng[i].lo;
    }
    *end = stop;
    return false;
}

static inline void mark_cell(unsigned plane, uint32_t cell) {
    const uint32_t w = cell >> 5;
    const uint32_t bit = k_bit[cell & 31u];
    for (unsigned c = 0; c < 2u; c++) {
        if ((s_pend[plane][c][w] & bit) == 0u) {
            s_pend[plane][c][w] |= bit;
            s_pend_n[plane][c]++;
        }
    }
}

/* A changed word of the tables at `a` (even): whatever tables hold it.
 * Returns whether any does. */
static bool mark_table_word(uint32_t a) {
    bool any = false;
    if (a >= s_rng[0].lo && a < s_rng[0].hi) {
        s_sat_dirty = true;
        any = true;
    }
    if (a >= s_rng[1].lo && a < s_rng[1].hi) {
        s_hs_dirty = true;
        any = true;
    }
    if (a >= s_rng[2].lo && a < s_rng[2].hi) {
        mark_cell(PA, (a - s_rng[2].lo) >> 1);
        any = true;
    }
    if (a >= s_rng[3].lo && a < s_rng[3].hi) {
        mark_cell(PB, (a - s_rng[3].lo) >> 1);
        any = true;
    }
    if (a >= s_rng[4].lo && a < s_rng[4].hi) {
        mark_cell(PW, (a - s_win_base) >> 1);
        any = true;
    }
    return any;
}

/* Cells [c0, c1] of a plane (inclusive), in both copies: mark_cell on each. */
static void mark_cells(unsigned plane, uint32_t c0, uint32_t c1) {
    for (unsigned c = 0; c < 2u; c++) {
        uint32_t *const pend = s_pend[plane][c];
        uint32_t n = 0u;
        for (uint32_t w = c0 >> 5; w <= c1 >> 5; w++) {
            uint32_t m = ~0u;
            if (w == c0 >> 5) m &= ~0u << (c0 & 31u);
            if (w == c1 >> 5) m &= ~0u >> (31u - (c1 & 31u));
            n += (uint32_t)__builtin_popcount(m & ~pend[w]);
            pend[w] |= m;
        }
        s_pend_n[plane][c] += n;
    }
}

static inline void mark_tile(uint32_t t) {
    t &= TILES - 1u;
    if ((s_tile_dirty[t >> 5] & k_bit[t & 31u]) == 0u) {
        s_tile_dirty[t >> 5] |= k_bit[t & 31u];
        s_tile_count++;
    }
}

/* Store n bytes at mirror address a (n even, a even); true when any changed. */
static bool store(uint32_t a, const uint8_t *src, uint32_t n) {
    uint8_t *d = &s_vram[a];
    if ((((uintptr_t)d | (uintptr_t)src | n) & 3u) == 0u) {
        uint32_t *dw = (uint32_t *)(void *)d;
        const uint32_t *sw = (const uint32_t *)(const void *)src;
        uint32_t diff = 0u;
        for (uint32_t i = 0; i < n / 4u; i++) {
            const uint32_t v = sw[i];
            diff |= dw[i] ^ v;
            dw[i] = v;
        }
        return diff != 0u;
    }
    uint32_t diff = 0u;
    for (uint32_t i = 0; i < n; i++) {
        diff |= (uint32_t)(d[i] ^ src[i]);
        d[i] = src[i];
    }
    return diff != 0u;
}

static void store_tiles(uint32_t a, const uint8_t *src, uint32_t n) {
    const uint32_t end = a + n;
    while (a < end) {
        uint32_t e = (a | 31u) + 1u;
        if (e > end) e = end;
#ifdef SOR1_RENDER
        /* A whole new tile, as nearly all are in play: not read back past the first word that differs.
         * By words: the packs' tiles are not all on a long's boundary, and store() took those by bytes. */
        if (e - a == 32u && ((uintptr_t)src & 1u) == 0u) {
            const rnd_word_t *const from = (const rnd_word_t *)(const void *)src;
            rnd_word_t *const to = (rnd_word_t *)(void *)&s_vram[a];
            uint32_t i = 0u;
            while (i < 16u && to[i] == from[i]) i++;
            if (i < 16u) mark_tile(a >> 5);
            for (; i < 16u; i++) to[i] = from[i];
            src += 32u;
            a = e;
            continue;
        }
#endif
        if (store(a, src, e - a)) mark_tile(a >> 5);
        src += e - a;
        a = e;
    }
}

/* Which of the five table ranges [a, end) meets, as bits. */
static unsigned ranges_met(uint32_t a, uint32_t end) {
    unsigned m = 0u;
    for (unsigned i = 0; i < 5u; i++) {
        if (a < s_rng[i].hi && end > s_rng[i].lo) m |= 1u << i;
    }
    return m;
}

/* Cells `m` (bits) of pend word `w` marked in both copies; the counts of
 * newly marked cells added to *n0 and *n1. */
static inline void mark_word(uint32_t *p0, uint32_t *p1, uint32_t w, uint32_t m, uint32_t *n0, uint32_t *n1) {
    *n0 += (uint32_t)__builtin_popcount(m & ~p0[w]);
    *n1 += (uint32_t)__builtin_popcount(m & ~p1[w]);
    p0[w] |= m;
    p1[w] |= m;
}

/* store_tables' loop for words that only one plane's table holds: each
 * changed word marks its cell in both copies (mark_cell), gathered a pend
 * word at a time (a run's cells are consecutive). Word loads and stores
 * when `src` is even (s_vram is aligned and `a` even). */
/* A plane's cells, and the pending count from which build_maps redraws it
 * whole (a quarter of them). */
static uint32_t rebuild_at(unsigned plane) {
    return (plane == PW ? (uint32_t)s_win_w * 28u : (uint32_t)s_plane_w * s_plane_h) / 4u;
}

static void store_plane(unsigned plane, uint32_t base, uint32_t a, const uint8_t *src, uint32_t n) {
#if SOR2_RND_MUTANT == 0
    /* Both copies will be redrawn whole from s_vram (a plane rewritten at
     * an area change): marking cells changes nothing, so only copy. */
    const uint32_t q = rebuild_at(plane);
    if (s_pend_n[plane][0] >= q && s_pend_n[plane][1] >= q) {
        memcpy(&s_vram[a], src, n);
        return;
    }
    if (n >= 32u) {
        /* A run of rows (a plane being written): skipped if it holds what
         * VRAM does, else copied and all its cells marked. A cell marked
         * but unchanged is only drawn again (put_cell writes what the copy
         * holds); the per-word test cost an area change about 460 FRT/128
         * ticks (research/m2.3-video.md). */
        if (memcmp(&s_vram[a], src, n) == 0) return;
        memcpy(&s_vram[a], src, n);
        uint32_t *const q0 = s_pend[plane][0];
        uint32_t *const q1 = s_pend[plane][1];
        uint32_t c0 = 0u, c1 = 0u;
        const uint32_t first = (a - base) >> 1, last = first + (n >> 1);
        for (uint32_t cell = first; cell < last;) {
            const uint32_t w = cell >> 5;
            const uint32_t stop = (w + 1u) << 5 < last ? (w + 1u) << 5 : last;
            const uint32_t lo = cell & 31u, cnt = stop - cell;
            const uint32_t m = (cnt == 32u ? 0xFFFFFFFFu : ((1u << cnt) - 1u)) << lo;
            mark_word(q0, q1, w, m, &c0, &c1);
            cell = stop;
        }
        s_pend_n[plane][0] += c0;
        s_pend_n[plane][1] += c1;
        return;
    }
#endif
    uint32_t *const p0 = s_pend[plane][0];
    uint32_t *const p1 = s_pend[plane][1];
    uint32_t n0 = 0u, n1 = 0u;
    uint32_t w = 0u, m = 0u;
    const bool words = ((uintptr_t)src & 1u) == 0u;
    for (const uint32_t end = a + n; a < end; a += 2u, src += 2u) {
        if (words) {
            rnd_word_t *const d = (rnd_word_t *)(void *)&s_vram[a];
            const uint16_t v = *(const rnd_word_t *)(const void *)src;
            if (*d == v) continue;
            *d = v;
        } else {
            uint8_t *const d = &s_vram[a];
            if (d[0] == src[0] && d[1] == src[1]) continue;
            d[0] = src[0];
            d[1] = src[1];
        }
        const uint32_t cell = (a - base) >> 1;
        if ((cell >> 5) != w) {
            if (m != 0u) mark_word(p0, p1, w, m, &n0, &n1);
            w = cell >> 5;
            m = 0u;
        }
        m |= k_bit[cell & 31u];
    }
    if (m != 0u) mark_word(p0, p1, w, m, &n0, &n1);
    s_pend_n[plane][0] += n0;
    s_pend_n[plane][1] += n1;
}

static void store_tables(uint32_t a, const uint8_t *src, uint32_t n) {
    const uint32_t end = a + n;
    const unsigned met = ranges_met(a, end);
    if ((met == 4u || met == 8u || met == 16u) && ((a | n) & 1u) == 0u) {
        /* Only plane A's, plane B's or the window's map. */
        if (met == 4u) store_plane(PA, s_rng[2].lo, a, src, n);
        else if (met == 8u) store_plane(PB, s_rng[3].lo, a, src, n);
        else store_plane(PW, s_win_base, a, src, n);
        return;
    }
    if (met == 1u || met == 2u) {
        /* Only the sprite table or only the line scroll table. */
        if (store(a, src, n)) {
            if (met == 1u) s_sat_dirty = true;
            else s_hs_dirty = true;
        }
        return;
    }
    for (; a < end; a += 2u, src += 2u) {
        if (s_vram[a] != src[0] || s_vram[a + 1u] != src[1]) {
            s_vram[a] = src[0];
            s_vram[a + 1u] = src[1];
            if (met != 0u) mark_table_word(a);
        }
    }
}

static void ev_vram(void *ctx, uint16_t dest, const uint8_t *bytes, uint32_t len) {
    (void)ctx;
    s_stats.vram_events++;
    s_stats.event_bytes += len;
    if (len == 2u && (dest & 1u) == 0u) {
        /* One word (the decoder's words at a stride, such as a plane
         * column): what the loop below does for it, without the range
         * walks. */
        uint8_t *const d = &s_vram[dest];
        if (d[0] == bytes[0] && d[1] == bytes[1]) return;
        d[0] = bytes[0];
        d[1] = bytes[1];
        if (!mark_table_word(dest)) mark_tile((uint32_t)dest >> 5);
        return;
    }
    uint32_t a = dest;
    const uint32_t end_all = (uint32_t)dest + len;
    while (a < end_all) {
        uint32_t end;
        const bool table = in_table(a, &end);
        if (end > end_all) end = end_all;
        if (!table) {
            store_tiles(a, bytes + (a - dest), end - a);
        } else {
            store_tables(a, bytes + (a - dest), end - a);
        }
        a = end;
    }
}

#ifdef SOR1_RENDER
/* `n` words, `inc` bytes apart (sor2_vdp_port.h). */
static void ev_vram_step(void *ctx, uint16_t dest, uint8_t inc, const uint8_t *words, uint32_t n) {
    const uint32_t end = dest + (n - 1u) * inc + 2u;
    if (ranges_met(dest, end) != 2u || dest < s_rng[1].lo || end > s_rng[1].hi || ((uintptr_t)words & 1u) != 0u) {
        for (uint32_t i = 0; i < n; i++) ev_vram(ctx, (uint16_t)(dest + i * inc), words + 2u * i, 2u);
        return;
    }
    /* All of it in the line scroll table, and in no other. */
    const rnd_word_t *w = (const rnd_word_t *)(const void *)words;
    uint32_t diff = 0u;
    for (uint32_t a = dest; a < end; a += inc) {
        rnd_word_t *const d = (rnd_word_t *)(void *)&s_vram[a];
        const uint16_t v = *w++;
        diff |= (uint32_t)(*d ^ v);
        *d = v;
    }
    if (diff != 0u) s_hs_dirty = true;
}
#endif

/* Everything in [lo, hi) changed (a fill or a copy; rare). */
static void mark_range(uint32_t lo, uint32_t hi) {
    uint32_t a = lo & ~1u;
    while (a < hi) {
        uint32_t end;
        const bool table = in_table(a, &end);
        if (end > hi) end = (hi + 1u) & ~1u;
        if (!table) {
            for (uint32_t t = a >> 5; t <= (end - 1u) >> 5; t++) mark_tile(t);
        } else {
            /* mark_table_word on each word of [a, end), table by table. */
            for (unsigned i = 0; i < 5u; i++) {
                const uint32_t lo = a > s_rng[i].lo ? a : s_rng[i].lo;
                const uint32_t hi = end < s_rng[i].hi ? end : s_rng[i].hi;
                if (lo >= hi) continue;
                if (i == 0u) {
                    s_sat_dirty = true;
                } else if (i == 1u) {
                    s_hs_dirty = true;
                } else {
                    const unsigned plane = i == 2u ? PA : i == 3u ? PB : PW;
                    const uint32_t base = i == 4u ? s_win_base : s_rng[i].lo;
                    const uint32_t w0 = (lo + 1u) & ~1u; /* the first even word in range */
                    if (w0 < hi) mark_cells(plane, (w0 - base) >> 1, (hi - 1u - base) >> 1);
                }
            }
        }
        a = end;
    }
}

static void mark_span(uint16_t dest, uint32_t len, uint8_t inc) {
    const uint32_t span = inc == 0u ? 2u : len * inc + 1u;
    if ((uint32_t)dest + span > 0x10000u || span >= 0x10000u) {
        mark_range(0u, 0x10000u);
    } else {
        mark_range(dest, (uint32_t)dest + span);
    }
}

static void ev_fill(void *ctx, uint16_t dest, uint8_t byte, uint32_t len, uint8_t inc) {
    (void)ctx;
    if (inc == 1u && ((dest | len) & 1u) == 0u && (uint32_t)dest + len <= 0x10000u) {
        memset(&s_vram[dest], byte, len); /* the bytes (dest + i) ^ 1 are [dest, dest + len) */
    } else if (inc == 1u && (dest & 1u) == 0u && (uint32_t)dest + len < 0x10000u) {
        /* An odd length (SoR2 clears a plane with $FFF): [dest, dest +
         * len - 1) as above, and the last byte, (dest + len - 1) ^ 1, is
         * dest + len. */
        memset(&s_vram[dest], byte, len - 1u);
        s_vram[dest + len] = byte;
    } else {
        for (uint32_t i = 0; i < len; i++) s_vram[(uint16_t)(dest + i * inc) ^ 1u] = byte;
    }
    mark_span((uint16_t)(dest & ~1u), len, inc);
}

static void ev_copy(void *ctx, uint16_t dest, uint16_t src, uint32_t len, uint8_t inc) {
    (void)ctx;
    for (uint32_t i = 0; i < len; i++) s_vram[(uint16_t)(dest + i * inc)] = s_vram[(uint16_t)(src + i)];
    mark_span((uint16_t)(dest & ~1u), len, inc);
}

static void ev_cram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    (void)ctx;
    for (uint32_t i = 0; i < n; i++) {
        const uint16_t v = (uint16_t)(((uint16_t)words[2u * i] << 8 | words[2u * i + 1u]) & 0x0EEEu);
        const uint32_t k = (index + i) & 63u;
        if (s_md_cram[k] != v) {
            s_md_cram[k] = v;
            s_cram_dirty |= (uint64_t)1u << k;
        }
    }
}

static void ev_vsram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    (void)ctx;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t k = index + i;
        if (k >= 40u) continue;
        const uint16_t v = (uint16_t)(((uint16_t)words[2u * i] << 8 | words[2u * i + 1u]) & 0x07FFu);
        if (s_vsram[k] != v) {
            s_vsram[k] = v;
            s_vs_dirty = true;
        }
    }
}

#ifdef SOR1_RENDER
/* Tiles of [a, end) that no table holds now. */
static void untable(uint32_t a, uint32_t end) {
    while (a < end) {
        uint32_t stop;
        const bool table = in_table(a, &stop);
        if (stop > end) stop = end;
        for (uint32_t t = a >> 5; !table && t <= (stop - 1u) >> 5; t++) mark_tile(t);
        a = stop;
    }
}

/*
 * A table moved or changed shape: only what that touches is drawn and sent again, not
 * every map and tile as in set_reg. Register 18 moves the window's band of rows (SoR1
 * does it a row a tick in Stage 8's talk): of the window, only its new rows.
 */
static void relayout(uint8_t reg) {
    range_t was[5];
    memcpy(was, s_rng, sizeof was);
    set_layout();
    if (reg == 17u || reg == 18u) {
        for (uint32_t a = s_rng[4].lo; a < s_rng[4].hi; a += 2u) {
            if (a < was[4].lo || a >= was[4].hi) mark_cell(PW, (a - s_win_base) >> 1);
        }
    } else {
        s_sat_dirty = s_hs_dirty = s_vs_dirty = true;
    }
    if (reg == 2u || reg == 16u) mark_cells(PA, 0u, MAP_CELLS - 1u);
    if (reg == 4u || reg == 16u) mark_cells(PB, 0u, MAP_CELLS - 1u);
    if (reg == 3u) mark_cells(PW, 0u, MAP_CELLS - 1u);
    for (unsigned i = 0; i < 5u; i++) untable(was[i].lo, was[i].hi);
}
#endif

static void set_reg(uint8_t reg, uint8_t value) {
    if (s_reg[reg] == value) return;
    s_reg[reg] = value;
#ifdef SOR1_RENDER
    if ((reg >= 2u && reg <= 5u) || reg == 13u || (reg >= 16u && reg <= 18u)) {
        s_regs_dirty = true;
        relayout(reg);
        return;
    }
#endif
    switch (reg) {
        case 2: case 3: case 4: case 12: case 16: case 17: case 18:
            /* The maps move or change shape: both copies whole. */
            s_regs_dirty = true;
            s_full[0] = s_full[1] = true;
            s_tiles_all = true;
            s_sat_dirty = s_hs_dirty = s_vs_dirty = true;
            set_layout();
            break;
        case 5:
        case 13:
            s_tiles_all = true;
            s_sat_dirty = s_hs_dirty = true;
            set_layout();
            break;
        case 11:
            s_hs_dirty = s_vs_dirty = true;
            break;
        case 1:
        case 7:
            s_regs_dirty = true;
            break;
        default:
            break;
    }
}

#ifdef SOR1_RENDER
/* SoR1 writes the window's height twice in a VBlank (4 rows, then 5 with a boss's
 * life bar): sor2_rnd_build takes the last value, not two layouts a frame. */
static uint8_t s_reg18;
#endif

static void ev_regs(void *ctx, uint8_t reg, uint8_t value) {
    (void)ctx;
#ifdef SOR1_RENDER
    if (reg == 18u) {
        s_reg18 = value;
        return;
    }
#endif
    set_reg(reg, value);
}

static const sor2_vdp_sink_t k_sink = { ev_regs, ev_vram, ev_cram, ev_vsram, ev_fill, ev_copy, NULL
#ifdef SOR1_RENDER
                                        , ev_vram_step
#endif
};

const sor2_vdp_sink_t *sor2_rnd_sink(void) { return &k_sink; }
const sor2_rnd_stats_t *sor2_rnd_stats(void) { return &s_stats; }

bool sor2_rnd_dark(void) {
    if (s_stats.display == 0u) return true;
    for (unsigned k = 0; k < 64u; k++) {
        if ((s_md_cram[k] & 0x0EEEu) != 0u) return false;
    }
    return true;
}

/* --- VDP2 setup ---------------------------------------------------------- */

#ifdef SOR1_RENDER
static vdp2_vram_t s_wide; /* setup_vdp2: WIDE for the wide maps' registers, else 0 */
#else
enum { s_wide = 0 };
#endif

static RND_COLD void cell_format(vdp2_scrn_t screen, vdp2_vram_t map, vdp2_vram_t chars) {
    const vdp2_scrn_cell_format_t f = {
        .scroll_screen = screen,
        .cc_count = VDP2_SCRN_CCC_PALETTE_16,
        .character_size = 1,
        .pnd_size = 2,
        .auxiliary_mode = 0,
        .plane_size = 1,
        .cp_table = chars,
        .color_palette = VDP2_CRAM_MODE_0_OFFSET(0, 0, 0),
        .map_bases.plane_a = map,
        .map_bases.plane_b = map + s_wide,
        .map_bases.plane_c = map,
        .map_bases.plane_d = map + s_wide,
    };
    vdp2_scrn_cell_format_set(&f);
}

static RND_COLD void regs_access(uint16_t *saved, volatile uint16_t *const *fields, unsigned n, bool store_them) {
    for (unsigned i = 0; i < n; i++) {
        if (store_them) {
            *fields[i] = saved[i];
        } else {
            saved[i] = *fields[i];
        }
    }
}

static void map_regs(unsigned copy, bool store_them) {
    vdp2_registers_t *const r = vdp2_regs_get();
    volatile uint16_t *const f[MAP_REGS] = { &r->mpofn, &r->mpabn0, &r->mpcdn0, &r->mpabn1, &r->mpcdn1,
                                             &r->mpabn2, &r->mpcdn2, &r->mpabn3, &r->mpcdn3 };
    regs_access(s_map_regs[copy], f, MAP_REGS, store_them);
}

static void ls_regs(unsigned copy, bool on, bool store_them) {
    vdp2_registers_t *const r = vdp2_regs_get();
    volatile uint16_t *const f[LS_REGS] = { &r->scrctl, &r->lsta0u, &r->lsta0l, &r->lsta1u, &r->lsta1l };
    regs_access(s_ls_regs[copy][on ? 1u : 0u], f, LS_REGS, store_them);
}

static RND_COLD void setup_vdp2(void) {
    const vdp2_vram_ctl_t ctl = {
        .coefficient_table = VDP2_VRAM_CTL_COEFFICIENT_TABLE_VRAM,
        .vram_mode = VDP2_VRAM_CTL_MODE_PART_BANK_BOTH,
    };
    /* Name reads in A0/A1, 4-bit character reads in B0/B1, one of each a
     * layer. The slots follow the VDP2 manual's section 3.3 (table 3.4: a
     * name read at T1 allows no character read at T4), which a console
     * enforces and Mednafen does not: a layer that breaks it is drawn 8 dots
     * to the right (D-157). CPU slots are the same in both banks of a pair,
     * after a slot without access (D-111). A0/A1 have as many as fit; B0/B1
     * could have a fifth, with NBG1's characters at T5: not measured. */
    const vdp2_vram_cycp_t cycp = {
        .pt = {
            { .t0 = VDP2_VRAM_CYCP_VCSTDR_NBG0, .t1 = VDP2_VRAM_CYCP_PNDR_NBG0,
              .t2 = VDP2_VRAM_CYCP_PNDR_NBG2, .t3 = VDP2_VRAM_CYCP_NO_ACCESS,
              .t4 = VDP2_VRAM_CYCP_CPU_RW, .t5 = VDP2_VRAM_CYCP_CPU_RW,
              .t6 = VDP2_VRAM_CYCP_CPU_RW, .t7 = VDP2_VRAM_CYCP_CPU_RW },
            { .t0 = VDP2_VRAM_CYCP_PNDR_NBG1, .t1 = VDP2_VRAM_CYCP_NO_ACCESS,
              .t2 = VDP2_VRAM_CYCP_PNDR_NBG3, .t3 = VDP2_VRAM_CYCP_NO_ACCESS,
              .t4 = VDP2_VRAM_CYCP_CPU_RW, .t5 = VDP2_VRAM_CYCP_CPU_RW,
              .t6 = VDP2_VRAM_CYCP_CPU_RW, .t7 = VDP2_VRAM_CYCP_CPU_RW },
            { .t0 = VDP2_VRAM_CYCP_CPU_RW, .t1 = VDP2_VRAM_CYCP_CPU_RW,
              .t2 = VDP2_VRAM_CYCP_CPU_RW, .t3 = VDP2_VRAM_CYCP_CPU_RW,
              .t4 = VDP2_VRAM_CYCP_NO_ACCESS, .t5 = VDP2_VRAM_CYCP_CHPNDR_NBG0,
              .t6 = VDP2_VRAM_CYCP_CHPNDR_NBG2, .t7 = VDP2_VRAM_CYCP_NO_ACCESS },
            { .t0 = VDP2_VRAM_CYCP_CPU_RW, .t1 = VDP2_VRAM_CYCP_CPU_RW,
              .t2 = VDP2_VRAM_CYCP_CPU_RW, .t3 = VDP2_VRAM_CYCP_CPU_RW,
              .t4 = VDP2_VRAM_CYCP_CHPNDR_NBG1, .t5 = VDP2_VRAM_CYCP_NO_ACCESS,
              .t6 = VDP2_VRAM_CYCP_CHPNDR_NBG3, .t7 = VDP2_VRAM_CYCP_NO_ACCESS },
        },
    };
    vdp2_vram_control_set(&ctl);
    vdp2_vram_cycp_set(&cycp);
    vdp2_cram_mode_set(0);

#ifdef SOR1_RENDER
    for (unsigned c = 0; c < 2u; c++) {
        s_wide = WIDE;
        cell_format(VDP2_SCRN_NBG0, MAP_A(c), B0_CHARS);
        cell_format(VDP2_SCRN_NBG1, MAP_B(c), B1_CHARS);
        cell_format(VDP2_SCRN_NBG3, MAP_B(c), B1_CHARS);
        s_wide = 0u;
        cell_format(VDP2_SCRN_NBG2, MAP_W(c), B0_CHARS);
        map_regs(2u + c, false);
    }
#endif
    for (unsigned c = 0; c < 2u; c++) {
        cell_format(VDP2_SCRN_NBG0, MAP_A(c), B0_CHARS);
        cell_format(VDP2_SCRN_NBG1, MAP_B(c), B1_CHARS);
        cell_format(VDP2_SCRN_NBG2, MAP_W(c), B0_CHARS);
        cell_format(VDP2_SCRN_NBG3, MAP_B(c), B1_CHARS);
        map_regs(c, false);
        for (unsigned on = 0; on < 2u; on++) {
            const vdp2_scrn_ls_format_t l0 = {
                .scroll_screen = VDP2_SCRN_NBG0, .table = LS_A(c), .interval = 0,
                .enable = on != 0u ? VDP2_SCRN_LS_HORZ : 0 };
            const vdp2_scrn_ls_format_t l1 = {
                .scroll_screen = VDP2_SCRN_NBG1, .table = LS_B(c), .interval = 0,
                .enable = on != 0u ? VDP2_SCRN_LS_HORZ : 0 };
            vdp2_scrn_ls_set(&l0);
            vdp2_scrn_ls_set(&l1);
            ls_regs(c, on != 0u, false);
        }
    }
    vdp2_scrn_priority_set(VDP2_SCRN_NBG0, 2);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG1, 2);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG2, 2);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG3, 2);
    vdp2_sprite_priority_set(0, 2);
    vdp2_sprite_priority_set(1, 4);
    /* Special priority per character on NBG0-NBG3 (N0SPRM-N3SPRM = 1). */
    vdp2_regs_get()->sfprmd = 0x0055u;
}

/* VDP1: the list head (system clip, local coordinates) and the sprite
 * command words by priority, palette and flips (EXP-0094). */
static RND_COLD void setup_vdp1(void) {
    const int16_vec2_t clip = INT16_VEC2_INITIALIZER(WIDTH - 1, HEIGHT - 1);
    memset(s_cmdts, 0, sizeof s_cmdts);
    vdp1_cmdt_system_clip_coord_set(&s_cmdts[0]);
    vdp1_cmdt_param_vertex_set(&s_cmdts[0], CMDT_VTX_SYSTEM_CLIP, &clip);
    vdp1_cmdt_local_coord_set(&s_cmdts[1]);
    vdp1_cmdt_end_set(&s_cmdts[2]);
    s_cmd_count = 3u;

    /* Pre-clipping off: it costs 4 VDP1 cycles a line (Mednafen
     * SetupDrawLine) and only pays for lines wholly off screen, which the
     * builder already drops by sprite and column (M2.3-verify). */
    const vdp1_cmdt_draw_mode_t mode = {
        .bits.color_mode = CMDT_PMOD_CM_COLOR_BANK_16_COLORS,
        .bits.end_code_disable = true,
        .bits.pre_clipping_disable = true,
    };
    vdp1_cmdt_t base = { 0 };
    vdp1_cmdt_normal_sprite_set(&base);
    vdp1_cmdt_param_draw_mode_set(&base, mode);
    const sor2_cmd_word_t *bw = (const sor2_cmd_word_t *)(const void *)&base;
    for (unsigned i = 0; i < 4u; i++) s_words.tail[i] = bw[4u + i];
    for (uint32_t k = 0; k < 32u; k++) {
        vdp1_cmdt_color_bank_t cb = { .raw = 0u };
        cb.type_0.data.pr = (k >> 4) & 1u;
        cb.type_0.data.cc = 0u;
        cb.type_0.data.dc = (uint16_t)(((k >> 2) & 3u) << 4);
        vdp1_cmdt_t c = base;
        vdp1_cmdt_param_color_mode0_set(&c, cb);
        vdp1_cmdt_param_horizontal_flip_set(&c, (k & 1u) != 0u);
        vdp1_cmdt_param_vertical_flip_set(&c, (k & 2u) != 0u);
        const sor2_cmd_word_t *cw = (const sor2_cmd_word_t *)(const void *)&c;
        s_words.head[k][0] = cw[0];
        s_words.head[k][1] = cw[1];
    }
}

static void pnd_table(void);

RND_COLD void sor2_rnd_reset(void) {
    pnd_table();
    memset(s_vram, 0, sizeof s_vram);
    memset(s_reg, 0, sizeof s_reg);
    memset(s_md_cram, 0, sizeof s_md_cram);
    memset(s_vsram, 0, sizeof s_vsram);
    memset(s_tile_dirty, 0, sizeof s_tile_dirty);
    memset(s_pend, 0, sizeof s_pend);
    memset(s_pend_n, 0, sizeof s_pend_n);
    memset(s_dup_have, 0, sizeof s_dup_have);
    memset(s_v1_lacks, 0, sizeof s_v1_lacks);
    memset(&s_stats, 0, sizeof s_stats);
    s_tile_count = 0u;
    s_tiles_all = true;
    s_full[0] = s_full[1] = true;
    s_sat_dirty = s_hs_dirty = s_vs_dirty = s_regs_dirty = true;
    s_cram_dirty = ~(uint64_t)0u;
    s_v1_store = s_list_store = 0u;
    s_v1_both = true;
    s_v1_put_vblank = sat_video_stats()->vblank_in - 1u;
    s_ls_on = false;
    s_ls_front = 0u;
    s_vcs_on = false;
    s_vcs_front = 0u;
    s_display = false;
    s_disp_mask = 0xFFFFu;
    s_cmd_count = 3u;
    vdp1_cmdt_end_set(&s_cmdts[2]);
    set_layout();
    s_map_front = 0u;
    map_regs(0u, true);
    ls_regs(0u, false, true);
}


/* --- the pause menu (M2.3-user) ------------------------------------------- */

/* A clean-room 5x7 font for the menu's letters, '#' set, at VDP1 VRAM
 * $30000 (above both sprite stores), 16 colours in CRAM 64-95, which the
 * game's 64 colours never reach. Drawn after the game's sprites at
 * priority 4, over every plane. */
enum {
    OV_CMDS = 80,
    OV_GLYPHS = 0x30000UL,
    OV_CRAM = 64u,
    OV_X = 88,
    OV_Y = 76,
    OV_ROW = 14,
};
#ifdef SOR1_RENDER
static const char k_ov_chars[] = " >ACDEFHILMNOPQRSTUY1203456789B"; /* with SYNTH */
#else
static const char k_ov_chars[] = " >ACDEFHILMNOPQRSTU1203456789B"; /* the last nine for sat_audio_fault_line */
#endif
static const char k_ov_font[][36] = {
    "...................................",
    ".#.....#.....#.....#...#...#...#...",
    ".###.#...##...##...#######...##...#",
    ".###.#...##....#....#....#...#.###.",
    "####.#...##...##...##...##...#####.",
    "######....#....####.#....#....#####",
    "######....#....####.#....#....#....",
    "#...##...##...#######...##...##...#",
    ".###...#....#....#....#....#...###.",
    "#....#....#....#....#....#....#####",
    "#...###.###.#.##.#.##...##...##...#",
    "#...###..##.#.##..###...##...##...#",
    ".###.#...##...##...##...##...#.###.",
    "####.#...##...#####.#....#....#....",
    ".###.#...##...##...##.#.##..#..##.#",
    "####.#...##...#####.#.#..#..#.#...#",
    ".#####....#.....###.....#....#####.",
    "#####..#....#....#....#....#....#..",
    "#...##...##...##...##...##...#.###.",
#ifdef SOR1_RENDER
    "#...##...#.#.#...#....#....#....#..",
#endif
    "..#...##....#....#....#....#...###.",
    ".###.#...#....#...#...#...#...#####",
    ".###.#...##..###.#.###..##...#.###.",
    "#####...#...#.....#.....##...#.###.",
    "...#...##..#.#.#..#.#####...#....#.",
    "######....####.....#....##...#.###.",
    "..##..#...#....####.#...##...#.###.",
    "#####....#...#...#...#....#....#...",
    ".###.#...##...#.###.#...##...#.###.",
    ".###.#...##...#.####....#...#..##..",
    "####.#...##...#####.#...##...#####.",
};
_Static_assert(sizeof k_ov_font / sizeof k_ov_font[0] == sizeof k_ov_chars - 1u, "a glyph for each character");

static const char *const *s_ov_lines;
static unsigned s_ov_n, s_ov_sel;
static bool s_ov_shown;

static RND_COLD void ov_setup(void) {
    volatile uint16_t *const v1 = (volatile uint16_t *)VDP1_VRAM(OV_GLYPHS);
    for (unsigned g = 0; g < sizeof k_ov_font / sizeof k_ov_font[0]; g++) {
        for (unsigned y = 0; y < 8u; y++) {
            for (unsigned w = 0; w < 2u; w++) { /* four pixels a word, the font at x 1-5 */
                uint16_t v = 0u;
                for (unsigned k = 0; k < 4u; k++) {
                    const unsigned x = w * 4u + k;
                    const bool on = y < 7u && x >= 1u && x <= 5u && k_ov_font[g][y * 5u + x - 1u] == '#';
                    v = (uint16_t)(v << 4 | (on ? 1u : 0u));
                }
                v1[g * 16u + y * 2u + w] = v;
            }
        }
    }
    volatile uint16_t *const cram = (volatile uint16_t *)VDP2_CRAM_ADDR(OV_CRAM);
    cram[1] = 0xFFFFu;      /* white letters */
    cram[2] = 0xB062u;      /* the navy box */
    cram[16 + 1] = 0x939Fu; /* yellow: the chosen row */
}

void sor2_rnd_text(const char *const lines[], unsigned n, unsigned selected) {
    s_ov_lines = lines;
    s_ov_n = n;
    s_ov_sel = selected;
}

/* The menu's commands from s_cmdts[at] (the list's end), and the end
 * after them; returns the list's new count. */
static uint16_t ov_put(uint16_t at) {
    vdp1_cmdt_color_bank_t cb = { .raw = 0u };
    cb.type_0.data.pr = 1u;
    cb.type_0.data.dc = (uint16_t)(OV_CRAM + 2u);
    vdp1_cmdt_t *c = &s_cmdts[at];
    const vdp1_cmdt_draw_mode_t box_mode = { .bits.color_mode = CMDT_PMOD_CM_COLOR_BANK_16_COLORS,
                                             .bits.end_code_disable = true };
    const int16_vec2_t box[4] = {
        INT16_VEC2_INITIALIZER(OV_X - 16, OV_Y - 10),
        INT16_VEC2_INITIALIZER(WIDTH - OV_X + 16, OV_Y - 10),
        INT16_VEC2_INITIALIZER(WIDTH - OV_X + 16, OV_Y + (int)s_ov_n * OV_ROW + 4),
        INT16_VEC2_INITIALIZER(OV_X - 16, OV_Y + (int)s_ov_n * OV_ROW + 4),
    };
    memset(c, 0, sizeof *c);
    vdp1_cmdt_polygon_set(c);
    vdp1_cmdt_param_draw_mode_set(c, box_mode);
    vdp1_cmdt_param_color_bank_set(c, cb);
    vdp1_cmdt_param_vertices_set(c, box);
    c++;
    const vdp1_cmdt_draw_mode_t mode = { .bits.color_mode = CMDT_PMOD_CM_COLOR_BANK_16_COLORS,
                                         .bits.end_code_disable = true };
    const vdp1_cmdt_t *const last = &s_cmdts[sizeof s_cmdts / sizeof s_cmdts[0] - 1u];
    for (unsigned r = 0; r < s_ov_n; r++) {
        cb.type_0.data.dc = (uint16_t)(OV_CRAM + (r == s_ov_sel ? 16u : 0u));
        const char *t = s_ov_lines[r];
        for (int x = r == s_ov_sel ? -12 : 0; *t != '\0' && c < last; x = x < 0 ? 0 : x + 8) {
            const char ch = x < 0 ? '>' : *t++; /* the cursor, 12 pixels before the row */
            const char *const at_ch = strchr(k_ov_chars, ch);
            if (ch == ' ' || at_ch == NULL) continue;
            const int16_vec2_t pos = INT16_VEC2_INITIALIZER(OV_X + x, OV_Y + (int)r * OV_ROW);
            memset(c, 0, sizeof *c);
            vdp1_cmdt_normal_sprite_set(c);
            vdp1_cmdt_param_draw_mode_set(c, mode);
            vdp1_cmdt_param_color_mode0_set(c, cb);
            vdp1_cmdt_param_char_base_set(c, OV_GLYPHS + (uint32_t)(at_ch - k_ov_chars) * 32u);
            vdp1_cmdt_param_size_set(c, 8u, 8u);
            vdp1_cmdt_param_vertex_set(c, CMDT_VTX_NORMAL_SPRITE, &pos);
            c++;
        }
    }
    vdp1_cmdt_end_set(c);
    return (uint16_t)(c - s_cmdts + 1);
}

RND_COLD void sor2_rnd_init(void) {
    setup_vdp2();
    setup_vdp1();
    ov_setup();
    memset((void *)B0_CHARS, 0, 0x10000u);
    memset((void *)B1_CHARS, 0, 0x10000u);
    memset((void *)VDP1_VRAM(V1_STORE(0u)), 0, 0x10000u);
    memset((void *)VDP1_VRAM(V1_STORE(1u)), 0, 0x10000u);
    sor2_rnd_reset();
}

/* --- build --------------------------------------------------------------- */

/* A VDP2 VRAM or CRAM copy for the VBlank, or now when the queue is full. */
static void put_vdp2(volatile void *dst, const void *src, uint32_t bytes) {
    if (sat_video_queue(dst, src, bytes)) {
        s_stats.queued_bytes += bytes;
    } else {
        volatile uint16_t *d = (volatile uint16_t *)dst;
        const uint16_t *s = (const uint16_t *)src;
        for (uint32_t i = 0; i < bytes / 2u; i++) d[i] = s[i];
        s_stats.direct_bytes += bytes;
    }
    s_stats.cost += bytes / 4u;
}

static void build_colors(void) {
    if (s_cram_dirty != 0u) {
        for (uint32_t i = 0; i < 64u; i++) {
            if ((s_cram_dirty >> i) & 1u) {
                s_cram_rgb[i] = rgb_of(s_md_cram[i]);
                s_stats.colors++;
                s_stats.cost++;
            }
        }
        put_vdp2((volatile void *)VDP2_CRAM_ADDR(0), s_cram_rgb, sizeof s_cram_rgb);
    }
    if (s_cram_dirty != 0u || s_regs_dirty) {
        sat_video_backdrop(rgb_of(s_md_cram[s_reg[7] & 63u]));
    }
    s_cram_dirty = 0u;
}

/* Tiles that moved out of a table range when a table moved. */
static RND_COLD void reclassify_tiles(void) {
    uint32_t a = 0u;
    while (a < 0x10000u) {
        uint32_t end;
        if (!in_table(a, &end)) {
            for (uint32_t t = a >> 5; t <= (end - 1u) >> 5; t++) mark_tile(t);
        }
        a = end;
    }
}

static void build_tiles(void) {
    if (s_tiles_all) {
        reclassify_tiles();
        s_tiles_all = false;
    }
    if (s_tile_count == 0u) return;
    /* VDP2: runs of changed tiles, both banks. */
    for (uint32_t t = 0; t < TILES;) {
        if ((s_tile_dirty[t >> 5] & k_bit[t & 31u]) == 0u) {
            if (s_tile_dirty[t >> 5] == 0u) t = (t | 31u) + 1u;
            else t++;
            continue;
        }
        uint32_t e = t + 1u;
        while (e < TILES && (s_tile_dirty[e >> 5] & k_bit[e & 31u]) != 0u) e++;
        put_vdp2((volatile void *)(B0_CHARS + t * 32u), &s_vram[t * 32u], (e - t) * 32u);
        put_vdp2((volatile void *)(B1_CHARS + t * 32u), &s_vram[t * 32u], (e - t) * 32u);
        t = e;
    }
    /*
     * VDP1: the store the current command list does not use, with what it
     * lacks from earlier frames. It was in the list handed over before the
     * last: wait until a VBlank has passed since that hand-over or the VDP1
     * has finished its field (EXP-0064). With the plot at the commit
     * (sat_video_vdp1_at_commit) that plot has ended unless it overran a
     * whole frame (its successor then dropped): wait for it to end.
     */
    if ((sat_video_stats()->vblank_in == s_v1_put_vblank &&
         (MEMORY_READ(16, VDP1(EDSR)) & VDP1_EDSR_CEF) == 0u) || sat_video_vdp1_plotting()) {
        s_stats.v1_waits++;
        while ((sat_video_stats()->vblank_in == s_v1_put_vblank &&
                (MEMORY_READ(16, VDP1(EDSR)) & VDP1_EDSR_CEF) == 0u) || sat_video_vdp1_plotting()) {
        }
    }
#ifdef SOR1_RENDER
    /*
     * One store: a list is plotted at its commit only (again when it is committed again, at
     * 50 ticks a second), and the last plot has ended here, so no list reads the store. (The
     * second one cost every tile twice, and after a screen's load a second tick of more than a frame.)
     */
    for (uint32_t w = 0; w < TILES / 32u; w++) {
        uint32_t todo = s_tile_dirty[w];
        s_tile_dirty[w] = 0u;
        for (uint32_t off = w << 10; todo != 0u; off += 32u, todo >>= 1) {
            if ((todo & 1u) == 0u) continue;
            const uint32_t *src = (const uint32_t *)(const void *)&s_vram[off];
            volatile uint32_t *dst = (volatile uint32_t *)VDP1_VRAM(V1_STORE(0u) + off);
            for (uint32_t i = 0; i < 8u; i++) dst[i] = src[i];
            s_stats.tiles_v1++;
            s_stats.cost += 8u;
        }
    }
#else
    const unsigned store = s_v1_store ^ 1u;
    uint32_t *const lacks = s_v1_lacks[store];
    uint32_t *const other = s_v1_lacks[store ^ 1u];
    const uint32_t base = V1_STORE(store);
    /* After a reset neither store is in a list yet: fill both at once, so
     * the next frame's tiles do not bring the whole load again. */
    const bool both = s_v1_both;
    const uint32_t base2 = V1_STORE(store ^ 1u);
    s_v1_both = false;
    for (uint32_t w = 0; w < TILES / 32u; w++) {
        const uint32_t dirty = s_tile_dirty[w];
        uint32_t todo = dirty | lacks[w];
        if (!both) other[w] |= dirty;
        lacks[w] = 0u;
        s_tile_dirty[w] = 0u;
        for (uint32_t bit = 0; todo != 0u; bit++, todo >>= 1) {
            if ((todo & 1u) == 0u) continue;
            const uint32_t off = ((w << 5) | bit) << 5;
            const uint32_t *src = (const uint32_t *)(const void *)&s_vram[off];
            volatile uint32_t *dst = (volatile uint32_t *)VDP1_VRAM(base + off);
            for (uint32_t i = 0; i < 8u; i++) dst[i] = src[i];
            if (both) {
                volatile uint32_t *dst2 = (volatile uint32_t *)VDP1_VRAM(base2 + off);
                for (uint32_t i = 0; i < 8u; i++) dst2[i] = src[i];
            }
            s_stats.tiles_v1++;
            s_stats.cost += 8u;
        }
    }
#endif
    s_stats.tiles += s_tile_count;
    s_tile_count = 0u;
#ifndef SOR1_RENDER
    s_v1_store = (uint8_t)store;
#endif
}

/* A Genesis name table entry as a 2-word pattern name (char base in
 * 32-byte units). */
static inline uint32_t pnd_of(uint16_t e, uint32_t chars) {
#if SOR2_RND_MUTANT == 2
    const uint32_t pal = ((uint32_t)(e >> 13) + 1u) & 3u;
#else
    const uint32_t pal = (uint32_t)(e >> 13) & 3u;
#endif
    return ((uint32_t)(e & 0x1800u) << 19) | ((uint32_t)(e & 0x8000u) << 14) | pal << 16 |
           (chars + (e & 0x07FFu));
}

/* pnd_of by an entry's high byte: s_pnd_hi[e >> 8] + chars + (e & 0xFF)
 * is pnd_of(e, chars) (chars + $7FF stays below $10000, so the sum does
 * not reach the upper half). Filled by sor2_rnd_reset. */
static uint32_t s_pnd_hi[256];

static RND_COLD void pnd_table(void) {
    for (uint32_t h = 0; h < 256u; h++) s_pnd_hi[h] = pnd_of((uint16_t)(h << 8), 0u);
}

/*
 * The rows of a 32-row plane A (PA) or B (PB) that the screen can show in
 * the page's lower half, as bits (bit j: the plane's row j at page row
 * 32 + j). NBG0 shows plane A, and NBG1 and NBG3 plane B, on at most the
 * 224 lines from the plane's vertical scroll v (VSRAM & 255): page rows
 * v >> 3 (below 32) to (v + 223) >> 3 (at most 59). A taller plane fills
 * the page with its own rows: none.
 */
static uint32_t dup_need(unsigned plane) {
#if SOR2_RND_MUTANT == 3
    return 0u; /* failure case: the repeated rows never written */
#endif
    if (s_plane_h != 32u) return 0u;
    uint32_t v = s_vsram[plane == PA ? 0u : 1u] & 0xFFu;
    if (plane == PA && (s_reg[11] & 4u) != 0u) {
        /* Column scroll: the rows the lowest-reaching column shows. */
        for (uint32_t c = 1u; c < 20u; c++) {
            const uint32_t vc = s_vsram[2u * c] & 0xFFu;
            if (vc > v) v = vc;
        }
    }
    const uint32_t last = (v + (HEIGHT - 1u)) >> 3;
    return last < 32u ? 0u : (2u << (last - 32u)) - 1u;
}

/* One page row: `v` at x, x + pw, ... below 64. */
static inline void put_row_cell(volatile uint32_t *page, uint32_t y, uint32_t cx, uint32_t pw, uint32_t v) {
    for (uint32_t x = cx; x < 64u; x += pw) {
        page[(y << 6) | x] = v;
        s_stats.map_cells++;
        s_stats.cost++;
    }
}

/* SoR1 draws the changed cells of a pend word, which are in one row, in one loop (put_cells). */
#if defined(SOR1_RENDER) && SOR2_RND_MUTANT == 0
#define ROW_CELLS 1
#else
#define ROW_CELLS 0
#endif
#if !ROW_CELLS
/* One Genesis cell into a map copy: its page row (and, for plane A or B,
 * the row 32 down when s_dup_have has it), repeated across the page. */
static void put_cell(unsigned plane, unsigned copy, uint32_t cell) {
    uint32_t cx, cy, pw, ph;
    uint32_t base;
    volatile uint32_t *page;
    uint32_t chars;
    if (plane == PW) {
        pw = s_win_w;
        ph = 32u;
        cx = cell & (pw - 1u);
        cy = cell / pw;
        if (cy >= 32u) return;
        base = s_win_base;
        page = (volatile uint32_t *)MAP_W(copy);
        chars = (B0_CHARS & 0x7FFFFu) >> 5;
    } else {
        pw = s_plane_w;
        ph = s_plane_h;
        cx = cell & (pw - 1u);
        cy = cell / pw;
        if (cy >= ph) return;
        base = plane == PA ? s_rng[2].lo : s_rng[3].lo;
        page = (volatile uint32_t *)(plane == PA ? MAP_A(copy) : MAP_B(copy));
        chars = ((plane == PA ? B0_CHARS : B1_CHARS) & 0x7FFFFu) >> 5;
    }
#ifdef SOR1_RENDER
    if (cx >= 64u) {
        page += WIDE / 4u;
        cx -= 64u;
    }
#endif
    if (cx >= 64u || cy >= 64u) return; /* 128-cell planes: not drawn */
    uint16_t e = vram_word(base + cell * 2u);
#if SOR2_RND_MUTANT == 1
    if (plane == PA) e &= 0x7FFFu;
#endif
    const uint32_t v = pnd_of(e, chars);
    put_row_cell(page, cy, cx, pw, v);
    if (plane != PW && ph == 32u && (s_dup_have[plane][copy] & k_bit[cy]) != 0u) {
        put_row_cell(page, cy + 32u, cx, pw, v);
    }
}
#else
/* put_cell for each of the cells `m` (bits) of pend word `w`. */
static void put_cells(unsigned plane, unsigned copy, uint32_t w, uint32_t m) {
    const uint32_t pw = plane == PW ? s_win_w : s_plane_w;
    const uint32_t cell = w << 5, cy = pw == 64u ? w >> 1 : pw == 32u ? w : w >> 2;
    if (cy >= (plane == PW ? 32u : s_plane_h) || cy >= 64u) return; /* rows 64 to 127: no map has them */
    const uint32_t base = plane == PW ? s_win_base : s_rng[2u + plane].lo;
    const uint32_t chars = ((plane == PB ? B1_CHARS : B0_CHARS) & 0x7FFFFu) >> 5;
    const uint16_t *e = (const uint16_t *)(const void *)&s_vram[(base + cell * 2u) & 0xFFFEu];
    volatile uint32_t *d = (volatile uint32_t *)(plane == PA ? MAP_A(copy) : plane == PB ? MAP_B(copy) : MAP_W(copy));
    uint32_t cx = cell & (pw - 1u);
    if (cx >= 64u) {
        d += WIDE / 4u;
        cx -= 64u;
    }
    d += (cy << 6) + cx;
    const bool dup = plane != PW && s_plane_h == 32u && (s_dup_have[plane][copy] & k_bit[cy]) != 0u;
    const uint32_t n = (uint32_t)__builtin_popcount(m) * (pw == 32u ? 2u : 1u) * (dup ? 2u : 1u);
    s_stats.map_cells += n;
    s_stats.cost += n;
    for (; m != 0u; m >>= 1, e++, d++) {
        if ((m & 1u) == 0u) continue;
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        const uint32_t v = s_pnd_hi[*e >> 8] + chars + (*e & 0xFFu);
#else
        const uint32_t v = s_pnd_hi[*e & 0xFFu] + chars + (*e >> 8);
#endif
        d[0] = v;
        if (pw == 32u) d[32] = v;
        if (!dup) continue;
        d[2048] = v; /* 32 rows down */
        if (pw == 32u) d[2080] = v;
    }
}
#endif

/*
 * Source row `cy` of a plane (`pw` cells at `base`) into page row `y`, and
 * page row y + 32 too when `dup`: the pattern names put_cell writes for
 * those cells, every `pw` cells across (128-cell rows cut at 64). Two
 * entries a long load (a row starts on a long: plane bases are 2 KiB
 * multiples, rows 64 bytes or more), each looked up by its high byte
 * (s_pnd_hi) and written straight to the page.
 */
static void put_plane_row(volatile uint32_t *page, uint32_t y, bool dup, uint32_t base, uint32_t chars, uint32_t pw,
                          uint32_t cy) {
    volatile uint32_t *const d0 = page + (y << 6);
    volatile uint32_t *const d1 = page + (((y + 32u) & 63u) << 6);
    const uint32_t n = pw < 64u ? pw : 64u;
    const uint32_t *s = (const uint32_t *)(const void *)&s_vram[(base + cy * pw * 2u) & 0xFFFCu];
    for (uint32_t cx = 0; cx < n; cx += 2u) {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        const uint32_t two = *s++;
#else
        const uint32_t two = __builtin_bswap32(*s++);
#endif
        const uint32_t v0 = s_pnd_hi[two >> 24] + chars + ((two >> 16) & 0xFFu);
        const uint32_t v1 = s_pnd_hi[(two >> 8) & 0xFFu] + chars + (two & 0xFFu);
        for (uint32_t x = cx; x < 64u; x += n) {
            d0[x] = v0;
            d0[x + 1u] = v1;
            if (dup) {
                d1[x] = v0;
                d1[x + 1u] = v1;
            }
        }
    }
    s_stats.map_cells += dup ? 128u : 64u;
    s_stats.cost += dup ? 128u : 64u;
#ifdef SOR1_RENDER
    /* Cells 64 to 127 (a plane's base is a multiple of 8 KiB). */
    if (pw == 128u && (base & 128u) == 0u) put_plane_row(page + WIDE / 4u, y, dup, base + 128u, chars, pw, cy);
#endif
}

/*
 * A whole map copy, row by row: what put_cell writes for each of `rows`
 * source rows of `pw` cells at `base`, in the same places (each row at its
 * page row, and 32 rows down too for the rows in `dup`; every `pw` cells
 * across the page; 128-cell rows cut at 64), as runs of 64 longs.
 */
static __attribute__((noinline)) void rebuild_plane(volatile uint32_t *page, uint32_t base, uint32_t chars, uint32_t pw,
                                                    uint32_t rows, uint32_t dup) {
    for (uint32_t cy = 0; cy < rows && cy < 64u; cy++) {
        put_plane_row(page, cy, cy < 32u && (dup & k_bit[cy]) != 0u, base, chars, pw, cy);
    }
}

/* The rows `rows` (bits) of plane A or B again 32 rows down in a copy. */
static void put_dups(unsigned plane, unsigned copy, uint32_t rows) {
    volatile uint32_t *const page = (volatile uint32_t *)(plane == PA ? MAP_A(copy) : MAP_B(copy));
    const uint32_t base = plane == PA ? s_rng[2].lo : s_rng[3].lo;
    const uint32_t chars = ((plane == PA ? B0_CHARS : B1_CHARS) & 0x7FFFFu) >> 5;
    for (uint32_t cy = 0; rows != 0u; cy++, rows >>= 1) {
        if ((rows & 1u) != 0u) put_plane_row(page, cy + 32u, false, base, chars, s_plane_w, cy);
    }
}

/* One plane of a map copy, whole (rebuild_plane with its layout); plane A
 * or B with the repeated rows the screen shows now (dup_need). */
static void rebuild_one(unsigned plane, unsigned copy) {
    const uint32_t chars_a = (B0_CHARS & 0x7FFFFu) >> 5;
    const uint32_t chars_b = (B1_CHARS & 0x7FFFFu) >> 5;
    if (plane == PA || plane == PB) {
        s_dup_have[plane][copy] = dup_need(plane);
        rebuild_plane((volatile uint32_t *)(plane == PA ? MAP_A(copy) : MAP_B(copy)),
                      plane == PA ? s_rng[2].lo : s_rng[3].lo, plane == PA ? chars_a : chars_b, s_plane_w, s_plane_h,
                      s_dup_have[plane][copy]);
    } else {
        rebuild_plane((volatile uint32_t *)MAP_W(copy), s_win_base, chars_a, s_win_w, 28u, 0u);
    }
}

static RND_COLD void rebuild_maps(unsigned copy) {
#if SOR2_RND_MUTANT == 0 || SOR2_RND_MUTANT == 3
    for (unsigned p = 0; p < PLANES; p++) rebuild_one(p, copy);
#else
    s_dup_have[PA][copy] = dup_need(PA);
    s_dup_have[PB][copy] = dup_need(PB);
    const uint32_t ab = (uint32_t)s_plane_w * s_plane_h;
    for (uint32_t cell = 0; cell < ab; cell++) {
        put_cell(PA, copy, cell);
        put_cell(PB, copy, cell);
    }
    for (uint32_t cell = 0; cell < (uint32_t)s_win_w * 28u; cell++) put_cell(PW, copy, cell);
#endif
    for (unsigned p = 0; p < PLANES; p++) {
        memset(s_pend[p][copy], 0, sizeof s_pend[p][copy]);
        s_pend_n[p][copy] = 0u;
    }
    s_full[copy] = false;
    s_stats.map_rebuilds++;
}

static void build_maps(void) {
    const unsigned back = s_map_front ^ 1u;
    bool wrote = false;
#ifdef SOR1_RENDER
    /* The shown copy lacks nothing: the back copy only catches up, and one plane drawn
     * whole is enough for a tick (after a screen's load the three took 85% of a frame). */
    const bool idle = !s_full[s_map_front] && (s_pend_n[PA][s_map_front] | s_pend_n[PB][s_map_front] |
                                               s_pend_n[PW][s_map_front]) == 0u &&
                      (dup_need(PA) & ~s_dup_have[PA][s_map_front]) == 0u &&
                      (dup_need(PB) & ~s_dup_have[PB][s_map_front]) == 0u;
    if (s_full[back] && idle) {
        s_full[back] = false;
        for (unsigned p = 0; p < PLANES; p++) s_pend_n[p][back] = MAP_CELLS;
    }
#else
    enum { idle = 0 };
#endif
    if (s_full[back]) {
        rebuild_maps(back);
        wrote = true;
    } else {
        for (unsigned p = 0; p < PLANES; p++) {
            if (s_pend_n[p][back] == 0u) continue;
            uint32_t *const pend = s_pend[p][back];
#if SOR2_RND_MUTANT == 0
            /* A quarter of the plane or more (a plane redrawn, cleared or
             * filled): the whole plane row by row, which writes the same
             * cells (the others already hold what it writes). */
            if (s_pend_n[p][back] >= rebuild_at(p)) {
                rebuild_one(p, back);
                memset(pend, 0, sizeof s_pend[p][back]);
                s_pend_n[p][back] = 0u;
                if (idle) return;
                wrote = true;
                continue;
            }
#endif
            for (uint32_t w = 0; w < MAP_WORDS; w++) {
                uint32_t m = pend[w];
                if (m == 0u) continue;
                pend[w] = 0u;
#if ROW_CELLS
                put_cells(p, back, w, m);
#else
                for (uint32_t bit = 0; m != 0u; bit++, m >>= 1) {
                    if ((m & 1u) != 0u) put_cell(p, back, (w << 5) | bit);
                }
#endif
            }
            s_pend_n[p][back] = 0u;
            wrote = true;
        }
    }
    /* Repeated rows the screen can now show (a vertical scroll change):
     * if the shown copy lacks some, the back copy gets them and shows. */
    const uint32_t need_a = dup_need(PA), need_b = dup_need(PB);
    if ((need_a & ~s_dup_have[PA][s_map_front]) != 0u || (need_b & ~s_dup_have[PB][s_map_front]) != 0u) {
        wrote = true;
    }
    if (wrote) {
        const uint32_t lack_a = need_a & ~s_dup_have[PA][back], lack_b = need_b & ~s_dup_have[PB][back];
        if (lack_a != 0u) put_dups(PA, back, lack_a);
        if (lack_b != 0u) put_dups(PB, back, lack_b);
        s_dup_have[PA][back] |= lack_a;
        s_dup_have[PB][back] |= lack_b;
        s_map_front = (uint8_t)back;
#ifdef SOR1_RENDER
        map_regs(s_plane_w == 128u ? 2u + back : back, true);
#else
        map_regs(back, true);
#endif
    }
}

/* A table's `n` words from s_vram. It ends inside with 40 cells across; with 32, which is not
 * drawn, the read of the sprites' may run 128 bytes on into the renderer's own data. */
#if defined(SOR1_RENDER) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define TABLE_WORDS(to, a, n) memcpy((to), &s_vram[a], 2u * (n))
#else
#define TABLE_WORDS(to, a, n)                                                    \
    do {                                                                         \
        for (uint32_t i_ = 0; i_ < (n); i_++) (to)[i_] = vram_word((a) + 2u * i_); \
    } while (0)
#endif

/* Scroll registers, line scroll tables, windows and display. */
static void build_scroll(void) {
    if (!s_hs_dirty && !s_vs_dirty) return;
    const uint32_t mask_x = (uint32_t)s_plane_w * 8u - 1u;
    const uint32_t mask_y = (uint32_t)s_plane_h * 8u - 1u;
    const uint32_t hs = s_rng[1].lo;
    const uint32_t hs_a = vram_word(hs) & 0x3FFu;
    const uint32_t hs_b = vram_word(hs + 2u) & 0x3FFu;
    const uint8_t mode = s_reg[11] & 3u;
    const fix16_t xa = (fix16_t)(((0u - hs_a) & mask_x) << 16);
    const fix16_t xb = (fix16_t)(((0u - hs_b) & mask_x) << 16);
    if (mode == 0u) {
        vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG0, xa);
        vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG1, xb);
        if (s_ls_on) {
            ls_regs(s_ls_front, false, true);
            s_ls_on = false;
        }
    } else {
        const unsigned copy = s_ls_front ^ 1u;
        TABLE_WORDS(sor2_tables.hscroll, hs, 512u);
        sor2_draw_line_scroll(mode, (uint16_t)mask_x, (volatile int32_t *)LS_A(copy), (volatile int32_t *)LS_B(copy));
        vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG0, 0);
        vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG1, 0);
        ls_regs(copy, true, true);
        s_ls_front = (uint8_t)copy;
        s_ls_on = true;
        s_stats.scroll_lines += 2u * HEIGHT;
        s_stats.cost += 2u * HEIGHT;
    }
    /* Vertical: plane A's 2-cell columns (register 11 bit 2) through the
     * NBG0 vertical cell scroll table, two 8-dot entries a column (41 for a
     * partly shown 41st cell), two copies switched at the commit; else the
     * full-screen value in the scroll register. */
    vdp2_registers_t *const r = vdp2_regs_get();
    if ((s_reg[11] & 4u) != 0u) {
        /* VDP2 lines its entries up with NBG0's cells (dots 8i - f to
         * 8i - f + 7, f each line's fine x scroll); the Genesis columns are
         * fixed 16-dot screen columns. With f > 0, up to f dots differ at a
         * boundary between columns that differ (M2.3-video record). */
        const unsigned copy = s_vcs_front ^ 1u;
        volatile uint32_t *const t = (volatile uint32_t *)VCS_A(copy);
        for (uint32_t i = 0; i < 41u; i++) {
            const uint32_t col = i >> 1 < 20u ? i >> 1 : 19u;
            t[i] = (s_vsram[2u * col] & mask_y) << 16;
        }
        const vdp2_scrn_vcs_format_t vf = { .scroll_screen = VDP2_SCRN_NBG0, .table = VCS_A(copy) };
        vdp2_scrn_vcs_set(&vf);
        s_vcs_front = (uint8_t)copy;
        s_vcs_on = true;
        s_stats.scroll_lines += 41u;
        s_stats.cost += 41u;
        vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG0, 0);
    } else {
        s_vcs_on = false;
        vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG0, (fix16_t)((s_vsram[0] & mask_y) << 16));
    }
    /* SCRCTL bit 0 (N0VCSC), after the line scroll registers' copy of it. */
    r->scrctl = (uint16_t)((r->scrctl & ~1u) | (s_vcs_on ? 1u : 0u));
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG1, (fix16_t)((s_vsram[1] & mask_y) << 16));
    /* The window region's plane B (NBG3) and the window (NBG2). */
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG3, xb);
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG3, (fix16_t)((s_vsram[1] & mask_y) << 16));
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG2, 0);
    vdp2_scrn_scroll_y_set(VDP2_SCRN_NBG2, 0);
    s_hs_dirty = false;
    s_vs_dirty = false;
}

/*
 * The Genesis window region (registers 17 and 18) as VDP2 windows: W0 the
 * band of rows, W1 the band of columns. NBG0 and NBG1 are transparent
 * inside either (OR); NBG2 and NBG3 outside both (AND of the outsides).
 * Returns whether the region is empty.
 */
static bool build_windows(void) {
    vdp2_registers_t *const r = vdp2_regs_get();
    const uint32_t vp = (s_reg[18] & 0x1Fu) * 8u;
    const bool down = (s_reg[18] & 0x80u) != 0u;
    const uint32_t hp = (s_reg[17] & 0x1Fu) * 16u;
    const bool right = (s_reg[17] & 0x80u) != 0u;
    uint32_t y0 = down ? vp : 0u, y1 = down ? HEIGHT : vp;
    uint32_t x0 = right ? hp : 0u, x1 = right ? WIDTH : hp;
    if (y1 > HEIGHT) y1 = HEIGHT;
    if (x1 > WIDTH) x1 = WIDTH;
    const bool rows = y0 < y1;
    const bool cols = x0 < x1;
    uint16_t inside = 0u, outside = 0x80u; /* LOG: 0 OR, 1 AND */
    if (rows) {
        r->wpsx0 = 0u;
        r->wpex0 = (uint16_t)((WIDTH - 1u) << 1);
        r->wpsy0 = (uint16_t)y0;
        r->wpey0 = (uint16_t)(y1 - 1u);
        inside |= 0x02u;          /* W0E, W0A = 0 (inside) */
        outside |= 0x03u;         /* W0E, W0A = 1 (outside) */
    }
    if (cols) {
        r->wpsx1 = (uint16_t)(x0 << 1);
        r->wpex1 = (uint16_t)((x1 - 1u) << 1);
        r->wpsy1 = 0u;
        r->wpey1 = (uint16_t)(HEIGHT - 1u);
        inside |= 0x08u;
        outside |= 0x0Cu;
    }
    r->wctla = (uint16_t)(inside << 8 | inside);   /* NBG1 | NBG0 */
    r->wctlb = (uint16_t)(outside << 8 | outside); /* NBG3 | NBG2 */
    return !rows && !cols;
}

static void build_display(bool on) {
    uint16_t mask = 0u;
    if (on) {
        mask = VDP2_SCRN_NBG0_DISP | VDP2_SCRN_NBG1_DISP;
        if (!build_windows()) mask |= VDP2_SCRN_NBG2_DISP | VDP2_SCRN_NBG3_DISP;
    }
    if (mask != s_disp_mask) {
        vdp2_scrn_display_clear();
        if (mask != 0u) vdp2_scrn_display_set((vdp2_scrn_disp_t)mask);
        s_disp_mask = mask;
    }
}

static void build_sprites(void) {
    const bool h40 = (s_reg[12] & 1u) != 0u;
    if (!s_sat_dirty && s_list_store == s_v1_store) return;
    const uint32_t sat = s_rng[0].lo;
    TABLE_WORDS(sor2_tables.sat, sat, 320u);
    const uint16_t n = sor2_draw_sprites(&s_words, h40, (uint16_t)(V1_STORE(s_v1_store) >> 3),
                                         (sor2_cmd_word_t (*)[8])(void *)&s_cmdts[0], 2u, MAX_CMDS + 2u);
    vdp1_cmdt_end_set(&s_cmdts[n]);
    s_cmd_count = (uint16_t)(n + 1u);
    s_list_store = s_v1_store;
    s_sat_dirty = false;
    s_stats.sprite_builds++;
    s_stats.sprite_cmds = n - 2u;
    s_stats.cost += 8u * (n - 2u) + 320u;
}

void sor2_rnd_build(void) {
    s_stats.frames++;
    s_stats.cost = 0u;
#ifdef SOR1_RENDER
    set_reg(18u, s_reg18);
#endif
    const bool on = (s_reg[1] & 0x40u) != 0u;
    s_stats.display = on ? 1u : 0u;
    if (on && ((s_reg[12] & 0x81u) != 0x81u || (s_reg[12] & 0x08u) != 0u ||
               (s_reg[12] & 0x06u) != 0u
#ifndef SOR1_RENDER
               || s_plane_w == 128u
#endif
               )) {
        s_stats.unsupported++;
    }
    build_colors();
    const uint16_t t_tiles = cpu_frt_count_get();
    build_tiles();
    s_stats.tile_ticks = (uint16_t)(cpu_frt_count_get() - t_tiles);
    const uint16_t t_maps = cpu_frt_count_get();
    build_maps();
    s_stats.map_ticks = (uint16_t)(cpu_frt_count_get() - t_maps);
    build_scroll();
    if (s_regs_dirty || on != s_display) {
        build_display(on);
    }
    s_regs_dirty = false;
    s_display = on;
    if (on) {
        build_sprites();
    } else if (s_cmd_count != 3u) {
        vdp1_cmdt_end_set(&s_cmdts[2]);
        s_cmd_count = 3u;
        s_sat_dirty = true;
    }
}

void sor2_rnd_set_original(bool on) {
    sor2_draw_original = on;
    s_sat_dirty = true;
}

void sor2_rnd_commit(void) {
    s_v1_put_vblank = sat_video_stats()->vblank_in;
    uint16_t count = s_cmd_count;
    if (s_ov_n != 0u) {
        count = ov_put((uint16_t)(s_cmd_count - 1u)); /* over the list's end */
    } else if (s_ov_shown) {
        vdp1_cmdt_end_set(&s_cmdts[s_cmd_count - 1u]); /* the end the menu covered */
    }
    s_ov_shown = s_ov_n != 0u;
    sat_video_commit(s_cmdts, count);
}
