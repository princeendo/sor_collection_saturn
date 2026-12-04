#include "sor2_draw.h"

#include <stddef.h>
#include <string.h>

sor2_tables_t sor2_tables;
_Static_assert(offsetof(sor2_tables_t, hscroll) % 4u == 0u, "hs_pair loads line pairs as 32-bit words");

/*
 * The VDP1 sprite commands (EXP-0099), as saturn_video.c's
 * build_vdp1_sprites made them from the guest VRAM: the link order walked
 * from entry 0 (a link of 0, out of range or already seen ends it), then
 * emitted back to front so entry 0 draws last; one command per 8-pixel
 * column (Mega Drive sprites are column-major, so a column's cells are
 * contiguous), or per cell where the column wraps the 2048 tiles.
 */
uint16_t sor2_draw_sprites(const sor2_sprite_words_t *w, bool h40, uint16_t srca_base,
                                   sor2_cmd_word_t (*cmds)[8], uint16_t first, uint16_t limit) {
    enum { WIDTH = 320, HEIGHT = 224 };
    const uint32_t max_sat = h40 ? 80u : 64u;
    const uint16_t *const sat = sor2_tables.sat;
    uint8_t order[80];
    bool visited[80];
    memset(visited, 0, sizeof(visited));

    uint32_t count = 0u;
    uint32_t idx = 0u;
    while (count < max_sat && !visited[idx]) {
        visited[idx] = true;
        order[count++] = (uint8_t)idx;
        const uint32_t next = sat[idx * 4u + 1u] & 0x007Fu;
        if (next == 0u || next >= max_sat) {
            break;
        }
        idx = next;
    }

    const uint32_t t4 = w->tail[0];
    const uint32_t t5 = w->tail[1];
    const uint32_t t6 = w->tail[2];
    const uint32_t t7 = w->tail[3];
    uint32_t n = first;
    for (int32_t s = (int32_t)count - 1; s >= 0 && n < limit; s--) {
        const uint16_t *const e = &sat[(uint32_t)order[s] * 4u];
        const uint16_t w0 = e[0];
        const uint16_t w1 = e[1];
        const uint16_t w2 = e[2];
        const uint16_t w3 = e[3];
        const int32_t sy0 = (int32_t)(w0 & 0x03FFu) - 128;
        const uint32_t v_cells = ((w1 >> 8) & 0x03u) + 1u;
        if (sy0 >= HEIGHT || sy0 + (int32_t)(v_cells * 8u) <= 0) {
            continue;
        }
        const int32_t sx0 = (int32_t)(w3 & 0x01FFu) - 128;
        const uint32_t h_cells = ((w1 >> 10) & 0x03u) + 1u;
        if (sx0 >= WIDTH || sx0 + (int32_t)(h_cells * 8u) <= 0) {
            continue;
        }
        const bool vflip = (w2 & 0x1000u) != 0u;
        const bool hflip = (w2 & 0x0800u) != 0u;
        const uint32_t base_tile = w2 & 0x07FFu;
        /* Priority (bit 15), palette (14-13), V and H flip (12, 11). */
        const uint32_t *const head = w->head[((w2 >> 11) & 0x1Fu)];
        const uint32_t c0 = head[0];
        const uint32_t c1 = head[1];

        for (uint32_t col = 0u; col < h_cells; col++) {
            const uint32_t src_col = hflip ? h_cells - 1u - col : col;
            const int32_t cx = sx0 + (int32_t)(col * 8u);
            if (cx <= -8 || cx >= WIDTH) {
                continue;
            }
            const uint32_t col_tile = (base_tile + src_col * v_cells) & 0x07FFu;
            const uint32_t xa = (uint32_t)(uint16_t)cx << 16;
            if (col_tile + v_cells <= 2048u) {
                if (n >= limit) {
                    break;
                }
                sor2_cmd_word_t *const c = cmds[n++];
                c[0] = c0;
                c[1] = c1;
                c[2] = (((srca_base + col_tile * 4u) & 0xFFFFu) << 16) | 0x100u | (v_cells * 8u);
                c[3] = xa | (uint16_t)sy0;
                c[4] = t4;
                c[5] = t5;
                c[6] = t6;
                c[7] = t7;
                continue;
            }
            for (uint32_t row = 0u; row < v_cells; row++) {
                if (n >= limit) {
                    break;
                }
                const int32_t cy = sy0 + (int32_t)(row * 8u);
                if (cy <= -8 || cy >= HEIGHT) {
                    continue;
                }
                const uint32_t src_row = vflip ? v_cells - 1u - row : row;
                const uint32_t tile = (col_tile + src_row) & 0x07FFu;
                sor2_cmd_word_t *const c = cmds[n++];
                c[0] = c0;
                c[1] = c1;
                c[2] = (((srca_base + tile * 4u) & 0xFFFFu) << 16) | 0x108u;
                c[3] = xa | (uint16_t)cy;
                c[4] = t4;
                c[5] = t5;
                c[6] = t6;
                c[7] = t7;
            }
        }
    }
    return (uint16_t)n;
}

/* Line scroll words 2n (plane A) and 2n + 1 (plane B), one 32-bit load on
 * the SH-2 (the table is word-aligned at a multiple of 4 in sor2_tables). */
static inline void hs_pair(uint32_t n, uint32_t *a, uint32_t *b) {
    const uint16_t *const p = &sor2_tables.hscroll[(2u * n) & 511u];
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    /* A may_alias load: a 4-byte memcpy here became a libc call copying
     * byte by byte, 224 a frame (EXP-0099 profile). */
    const uint32_t v = *(const sor2_cmd_word_t *)(const void *)p;
    *a = v >> 16;
    *b = v & 0xFFFFu;
#else
    *a = p[0];
    *b = p[1];
#endif
}

static inline int32_t ls_fix(uint32_t w, uint32_t mask_x) {
    return (int32_t)(((0u - (w & 0x03FFu)) & mask_x) << 16);
}

/*
 * NBG0/NBG1 line scroll from the line scroll snapshot (EXP-0099): 224
 * fix16 values a plane, as saturn_video.c's loops made them. Mode 2: one
 * pair per 8-line cell; mode 1: the first 8 lines' pairs repeat; mode 3:
 * one pair per line. Mode 0 (uniform) is not converted here.
 */
void sor2_draw_line_scroll(uint8_t mode, uint16_t mask_x, volatile int32_t *ls_a,
                             volatile int32_t *ls_b) {
    enum { HEIGHT = 224 };
    uint32_t a;
    uint32_t b;
    if (mode == 2u) {
        for (uint32_t cell = 0u; cell < HEIGHT; cell += 8u) {
            hs_pair(cell, &a, &b);
            const int32_t va = ls_fix(a, mask_x);
            const int32_t vb = ls_fix(b, mask_x);
            for (uint32_t dy = 0u; dy < 8u; dy++) {
                ls_a[cell + dy] = va;
                ls_b[cell + dy] = vb;
            }
        }
        return;
    }
    for (uint32_t y = 0u; y < HEIGHT; y++) {
        hs_pair(mode == 1u ? (y & 7u) : y, &a, &b);
        ls_a[y] = ls_fix(a, mask_x);
        ls_b[y] = ls_fix(b, mask_x);
    }
}
