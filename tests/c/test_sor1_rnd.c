/*
 * SoR1's build of the renderer against md_render without the game: random writes to random
 * places, and the picture after each frame (tests/parity/sor1_pictures.h), in Smooth and in
 * Original. The registers are those SoR1 moves: the bases of the tables, planes of 32, 64
 * and 128 cells (and 32 by 128, which it does not), the window's rows, the scroll mode and the display.
 */
#define SOR1_RENDER
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vdp_port_shadow.h"

static vdp_shadow_t s_shadow;
static uint8_t g_wram[0x10000];

#include "../parity/sor1_pictures.h"

const uint8_t *sor2_vdp_port_source(uint32_t src, uint32_t len) { /* no DMA goes through the decoder here */
    (void)src;
    (void)len;
    abort();
}

static uint32_t s_seed = 1u;
static uint32_t next(uint32_t n) {
    s_seed ^= s_seed << 13;
    s_seed ^= s_seed >> 17;
    s_seed ^= s_seed << 5;
    return s_seed % n;
}

static void reg(uint8_t r, uint8_t v) { both_regs(&s_shadow, r, v); }

/* The renderer takes no tile from a table's memory (sor2_rnd.c in_table), so the tiles are in
 * the lower half of VRAM and the tables in the upper, whose words name lower tiles only. */
static void random_event(void) {
    static uint16_t words[1024];
    static const uint8_t k_size[] = { 0x01u, 0x11u, 0x03u, 0x00u, 0x30u };
    const bool tables = next(2u) != 0u;
    const uint32_t half = tables ? 0x8000u : 0u;
    for (unsigned i = 0; i < 1024u; i++) {
        const uint32_t v = next(0x10000u) & (tables ? 0xFBEFu : 0xFFFFu);
        words[i] = (uint16_t)(v << 8 | v >> 8); /* bytes in the 68000's order */
    }
    const uint8_t *const w = (const uint8_t *)words;
    const uint16_t at = (uint16_t)(half + next(0x4000u) * 2u);
    const uint32_t room = (half + 0x8000u - at) / 2u;
    switch (next(40u)) {
        case 0: reg(2u, (uint8_t)((4u + next(4u)) << 3)); break;
        case 1: reg(3u, next(3u) == 0u ? 0x18u : (uint8_t)((8u + next(8u)) << 2)); break; /* $6000: main */
        case 2: reg(4u, (uint8_t)(4u + next(4u))); break;
        case 3: reg(5u, (uint8_t)((32u + next(32u)) << 1)); break;
        case 4: /* line scroll and the window in turn: plane B in the window's rows has no line scroll (NBG3) */
            reg(11u, next(2u) != 0u ? 3u : next(2u) != 0u ? 2u : 0u);
            if (s_shadow.reg[11] != 0u) reg(18u, 0u);
            break;
        case 5: reg(13u, (uint8_t)(32u + next(32u))); break;
        case 6: reg(16u, k_size[next(5u)]); break;
        case 7: case 8: case 9: case 10: case 11: case 12:
            if (s_shadow.reg[11] == 0u) reg(18u, (uint8_t)(next(30u) | (next(8u) == 0u ? 0x80u : 0u)));
            break;
        case 13: reg(1u, next(6u) == 0u ? 0x34u : 0x74u); break;
        case 14: reg(7u, (uint8_t)next(64u)); break;
        case 15: both_fill(&s_shadow, at, w[0] & 0xEBu, 2u * (1u + next(room)), 1u); break;
        case 16: case 17: case 18: { /* a DMA at a stride: often half of the scroll table */
            const bool scroll = tables && next(2u) != 0u;
            const uint8_t inc = scroll ? (next(2u) != 0u ? 4u : 32u) : (uint8_t)(4u + 2u * next(62u));
            const uint32_t dest = scroll ? ((s_shadow.reg[13] & 0x3Fu) << 10) + 2u * next(2u) : at;
            const uint32_t n = scroll ? 1024u / inc : 1u + next(256u);
            const uint32_t most = (half + 0x8000u - dest + inc - 1u) / inc;
            both_step(&s_shadow, (uint16_t)dest, inc, w, n < most ? n : most);
            break;
        }
        case 19: both_cram(&s_shadow, 0u, w, 64u); break;
        case 20: case 21: case 22: both_vsram(&s_shadow, 0u, w, 2u); break;
        case 23: reg(12u, s_shadow.reg[12] ^ 0x01u); break; /* 32 cells, main: every map is due */
        case 24: case 25: case 26: { /* a crowd: 20 to 80 linked sprites in 96 lines, over a line's 20 or 320 dots, some of them masks */
            uint8_t *const e = (uint8_t *)words;
            const uint32_t count = 20u + next(61u), top = 120u + next(200u);
            for (uint32_t i = 0; i < count; i++) {
                const uint32_t y = top + next(96u), x = next(24u) == 0u ? 0u : 100u + next(340u);
                const uint32_t tile = next(0x10000u) & 0xFBEFu; /* its 16 tiles in the lower half */
                const uint8_t k[8] = { (uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(next(2u) << 3 | next(4u)), /* 8 or 24 dots */
                                       (uint8_t)(i + 1u < count ? i + 1u : 0u), (uint8_t)(tile >> 8), (uint8_t)tile,
                                       (uint8_t)(x >> 8), (uint8_t)x };
                memcpy(&e[8u * i], k, sizeof k);
            }
            both_vram(&s_shadow, (uint16_t)((s_shadow.reg[5] & 0x7Eu) << 9), w, 8u * count);
            break;
        }
        case 27: /* a tile sent again with only its last word changed */
            memcpy(words, &s_vram[at & 0x7FE0u], 32u);
            words[15] ^= 0x0101u;
            both_vram(&s_shadow, at & 0x7FE0u, w, 32u);
            break;
        default: {
            const uint32_t n = next(3u) == 0u ? 1u : 1u + next(1024u);
            both_vram(&s_shadow, at, w, 2u * (n < room ? n : room));
            break;
        }
    }
}

/* Every tile with no part in a table is in both VDP2 banks and the VDP1's store, whether a cell or a sprite shows it or not. */
static uint32_t stale_tiles(void) {
    uint32_t stale = 0u;
    for (uint32_t t = 0; t < TILES; t++) {
        const uint8_t *const want = &s_vram[t * 32u];
        if (ranges_met(t * 32u, t * 32u + 32u) != 0u) continue;
        stale += memcmp((const void *)(uintptr_t)(B0_CHARS + t * 32u), want, 32u) != 0 ||
                 memcmp((const void *)(uintptr_t)(B1_CHARS + t * 32u), want, 32u) != 0 ||
                 memcmp((const void *)(uintptr_t)VDP1_VRAM(V1_STORE(0u) + t * 32u), want, 32u) != 0;
    }
    return stale;
}

/* Every cell of a map copy that lacks none, with its repeats across (planes of 32 cells) and 32 rows down. */
static uint32_t stale_cells(void) {
    uint32_t stale = 0u;
    for (unsigned k = 0; k < 2u * PLANES; k++) {
        const unsigned p = k / 2u, c = k % 2u;
        if (s_full[c] || s_pend_n[p][c] != 0u) continue;
        const volatile uint32_t *const map = (const volatile uint32_t *)(p == PA ? MAP_A(c) : p == PB ? MAP_B(c) : MAP_W(c));
        const uint32_t w = p == PW ? s_win_w : s_plane_w, h = p == PW ? 28u : s_plane_h < 64u ? s_plane_h : 64u;
        const uint32_t base = p == PW ? s_win_base : s_rng[2u + p].lo, chars = ((p == PB ? B1_CHARS : B0_CHARS) & 0x7FFFFu) >> 5;
        for (uint32_t y = 0; y < h; y++) {
            const bool twice = p != PW && h == 32u && (s_dup_have[p][c] >> y & 1u) != 0u;
            for (uint32_t x = 0; x < (w > 64u ? w : 64u); x++) {
                const uint32_t at = base + (y * w + x % w) * 2u, d = (x >= 64u ? WIDE / 4u : 0u) + y * 64u + x % 64u;
                if (p == PW && (at < s_rng[4].lo || at >= s_rng[4].hi)) continue; /* a row that cannot show is not kept */
                const uint32_t want = pnd_of(vram_word(at), chars);
                stale += (uint32_t)(map[d] != want) + (uint32_t)(twice && map[d + 2048u] != want);
            }
        }
    }
    return stale;
}

/* The audit counts a store to the scroll table of each kind, with the display on, outside the handler. */
static bool audit_counts(void) {
    static const uint8_t zero[8] = { 0u };
    const uint16_t table = (uint16_t)s_rng[1].lo;
    const unsigned long before = s_lit[3], columns = s_columns;
    const uint8_t mode = s_shadow.reg[11];
    reg(11u, 0x04u);
    reg(11u, mode);
    reg(1u, 0x74u);
    s_handler = false;
    both_vram(&s_shadow, table, zero, 2u);
    both_fill(&s_shadow, (uint16_t)(table - 1u), 0u, 2u, 1u);
    both_copy(&s_shadow, (uint16_t)(table - 1u), 0u, 2u, 1u);
    both_step(&s_shadow, (uint16_t)(table - 4u), 4u, zero, 2u);
    both_step(&s_shadow, (uint16_t)(table - 8u), 4u, zero, 2u); /* ends before it */
    return s_lit[3] == before + 4u && s_columns == columns + 1u;
}

/* What the pictures cannot show: a sprite past tile 2047 goes on at tile 0, and a list never passes its limit. */
static bool list_edges(void) {
    static sor2_cmd_word_t list[24][8];
    const uint16_t sat[4] = { 128u + 50u, 0x0F00u, 2044u, 128u + 50u }; /* 4 x 4 cells, tiles 2044 to 2047 and 0 to 11 */
    memcpy(sor2_tables.sat, sat, sizeof sat);
    const unsigned wrapped = sor2_draw_sprites(&s_words, true, 0u, list, 0u, 24u);
    bool ok = wrapped == 4u && list[0][2] >> 16 == 2044u * 4u && list[1][2] >> 16 == 0u && list[3][2] >> 16 == 8u * 4u;
    sor2_tables.sat[2] = 100u;
    list[2][0] = 0x5A5A5A5Au;
    return sor2_draw_sprites(&s_words, true, 0u, list, 0u, 2u) == 2u && list[2][0] == 0x5A5A5A5Au && ok;
}

int main(void) {
    unsigned long stale = 0u, cells = 0u;
    picture_sink();
    s_every = 1u;
    reg(12u, 0x81u);
    reg(16u, 0x01u);
    reg(2u, 0x20u);
    reg(3u, 0x28u);
    reg(4u, 0x06u);
    reg(5u, 0x78u);
    reg(13u, 0x3Eu);
    reg(1u, 0x74u);
    for (unsigned long tick = 1; tick <= 6000u; tick++) {
        pictures_before(tick);
        for (uint32_t k = next(8u) == 0u ? 20u : next(3u); k != 0u; k--) random_event();
        /* With the window at $6000, among the tiles, some tiles are cells: no picture then, but
         * what was written there must be in the tiles after it. Nor with 32 cells, or with planes 128
         * high, whose lower rows no map has: but they must leave the window's map as it is. */
        s_every = s_shadow.reg[3] == 0x18u || s_shadow.reg[12] != 0x81u || s_shadow.reg[16] == 0x30u ? 1000000u : 1u;
        pictures(tick);
        stale += stale_tiles();
        cells += stale_cells();
    }
    audit();
    printf("sor1 renderer: %lu pictures, %lu wrong; %lu stale tiles, %lu stale cells; %lu maps or line tables drawn while shown\n", s_pictures, s_wrong, stale,
           cells, s_torn);
    const bool edges = list_edges();
    if (!edges) printf("a sprite list's edges are wrong\n");
    const bool counted = audit_counts();
    if (!counted) printf("the audit misses a store to the scroll table or a column scroll setting\n");
    return edges && counted && s_wrong == 0u && stale == 0u && cells == 0u && s_torn == 0u && s_pictures > 2000u ? 0 : 1;
}
