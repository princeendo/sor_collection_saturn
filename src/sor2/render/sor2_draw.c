#include "sor2_draw.h"

#include <stddef.h>
#include <string.h>

sor2_tables_t sor2_tables;
bool sor2_draw_original;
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

    /* Display: Original (boot_handoff_t.sprite_mode 1): the Genesis's
     * per-line limits as md_render applies them, walking the link order on
     * each screen line: a sprite on a line that already has 20 is dropped
     * there; otherwise it keeps its leftmost dots until the line's sprite
     * dots reach 320. keep[s][r] is what sprite order[s] keeps of its row
     * r; a sprite cut anywhere is drawn under VDP1 user clip rectangles,
     * one a run of rows keeping the same dots. (A sprite at x 0 masks the
     * rest of its lines on the Genesis; SoR2 never places one: EXP-0097.) */
    static uint8_t keep[80][32];
    bool cut[80];
#ifdef SOR1_RENDER
    /* SoR1 keeps its players out of the score panel with one: in both
     * modes, a sprite after it keeps no dots of the lines it covers. */
    uint8_t masked[HEIGHT];
    int32_t mask_lo = HEIGHT, mask_hi = 0; /* all masked lines are in [lo, hi) */
    memset(masked, 0, sizeof masked);
    for (uint32_t s = 0; s < count && !sor2_draw_original; s++) {
        const uint16_t *const e = &sat[(uint32_t)order[s] * 4u];
        const int32_t sy0 = (int32_t)(e[0] & 0x03FFu) - 128;
        const int32_t rows = (int32_t)(((e[1] >> 8) & 0x03u) + 1u) * 8;
        const uint8_t wd = (uint8_t)((((e[1] >> 10) & 0x03u) + 1u) * 8u);
        const int32_t y0 = sy0 < 0 ? 0 : sy0;
        const int32_t y1 = sy0 + rows < HEIGHT ? sy0 + rows : HEIGHT;
        cut[s] = false;
        if (y0 >= y1) continue;
        if ((e[3] & 0x01FFu) == 0u) {
            memset(&masked[y0], 1, (size_t)(y1 - y0));
            if (y0 < mask_lo) mask_lo = y0;
            if (y1 > mask_hi) mask_hi = y1;
        } else if (y0 < mask_hi && y1 > mask_lo) {
            for (int32_t y = y0; y < y1; y++) {
                keep[s][y - sy0] = masked[y] != 0u ? 0u : wd;
                if (masked[y] != 0u) cut[s] = true;
            }
        }
    }
    /*
     * Only the lines that lose dots are walked: those a mask covers, and those over 20
     * sprites or 320 dots, counted at each sprite's first line and the line after its last.
     */
    uint8_t loses[HEIGHT], before[HEIGHT + 1]; /* before[y]: the losing lines above y */
    if (sor2_draw_original) {
        int16_t step_n[HEIGHT + 1], step_px[HEIGHT + 1];
        memset(step_n, 0, sizeof step_n);
        memset(step_px, 0, sizeof step_px);
        memset(loses, 0, sizeof loses);
        for (uint32_t s = 0; s < count; s++) {
            const uint16_t *const e = &sat[(uint32_t)order[s] * 4u];
            const int32_t sy0 = (int32_t)(e[0] & 0x03FFu) - 128;
            const int32_t end = sy0 + (int32_t)(((e[1] >> 8) & 0x03u) + 1u) * 8;
            const int16_t wd = (int16_t)((((e[1] >> 10) & 0x03u) + 1u) * 8u);
            const int32_t y0 = sy0 < 0 ? 0 : sy0;
            const int32_t y1 = end < HEIGHT ? end : HEIGHT;
            cut[s] = false;
            if (y0 >= y1) continue;
            step_n[y0]++;
            step_n[y1]--;
            step_px[y0] = (int16_t)(step_px[y0] + wd);
            step_px[y1] = (int16_t)(step_px[y1] - wd);
            if ((e[3] & 0x01FFu) == 0u) memset(&loses[y0], 1, (size_t)(y1 - y0));
        }
        int32_t n = 0, px = 0, lost = 0;
        for (int32_t y = 0; y < HEIGHT; y++) {
            n += step_n[y];
            px += step_px[y];
            if (n > 20 || px > WIDTH) loses[y] = 1u;
            before[y] = (uint8_t)lost;
            lost += loses[y];
        }
        before[HEIGHT] = (uint8_t)lost;
    }
#endif
    if (sor2_draw_original) {
        uint8_t line_n[HEIGHT];
        uint16_t line_px[HEIGHT];
        memset(line_n, 0, sizeof line_n);
        memset(line_px, 0, sizeof line_px);
        for (uint32_t s = 0; s < count; s++) {
            const uint16_t *const e = &sat[(uint32_t)order[s] * 4u];
            const int32_t sy0 = (int32_t)(e[0] & 0x03FFu) - 128;
            const uint32_t rows = (((e[1] >> 8) & 0x03u) + 1u) * 8u;
            const uint32_t wd = (((e[1] >> 10) & 0x03u) + 1u) * 8u;
            cut[s] = false;
#ifdef SOR1_RENDER
            const int32_t y0 = sy0 < 0 ? 0 : sy0;
            const int32_t y1 = sy0 + (int32_t)rows < HEIGHT ? sy0 + (int32_t)rows : HEIGHT;
            if (y0 >= y1 || before[y0] == before[y1]) continue;
            memset(&keep[s][y0 - sy0], (int)wd, (size_t)(y1 - y0));
#endif
            for (uint32_t r = 0; r < rows; r++) {
                const int32_t y = sy0 + (int32_t)r;
                if (y < 0 || y >= HEIGHT) continue;
                uint32_t k = 0u;
#ifdef SOR1_RENDER
                if (loses[y] == 0u) continue;
                if ((e[3] & 0x01FFu) == 0u) masked[y] = 1u;
                if (masked[y] != 0u) line_n[y] = 20u;
#endif
                if (line_n[y] < 20u) {
                    line_n[y]++;
                    const uint32_t room = line_px[y] < WIDTH ? (uint32_t)WIDTH - line_px[y] : 0u;
                    k = wd < room ? wd : room;
                    line_px[y] = (uint16_t)(line_px[y] + k);
                }
                keep[s][r] = (uint8_t)k;
                if (k < wd) cut[s] = true;
            }
        }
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
        uint32_t c1 = head[1];
#ifdef SOR1_RENDER
        const bool clipped = cut[s];
#else
        const bool clipped = sor2_draw_original && cut[s];
#endif
        /* Rows [run0, run1) keeping kx dots: one clip rectangle, then the
         * sprite's columns that reach into it (all rows when not cut). */
        uint32_t run0 = 0u;
        const uint32_t rows = v_cells * 8u;
        while (run0 < rows) {
            uint32_t run1 = rows;
            uint32_t kx = h_cells * 8u;
            if (clipped) {
                c1 = head[1] | (0x0400u << 16); /* PMOD Clip: inside the user clip rectangle */
                const int32_t y0 = sy0 + (int32_t)run0;
                if (y0 < 0 || y0 >= HEIGHT || keep[s][run0] == 0u) {
                    run0++;
                    continue;
                }
                kx = keep[s][run0];
                run1 = run0 + 1u;
                while (run1 < rows && sy0 + (int32_t)run1 < HEIGHT && keep[s][run1] == kx) run1++;
                if (n >= limit) break;
                const int32_t x0 = sx0 < 0 ? 0 : sx0;
                const int32_t x1 = sx0 + (int32_t)kx - 1;
                if (x1 < 0) {
                    run0 = run1;
                    continue;
                }
                sor2_cmd_word_t *const u = cmds[n++];
                u[0] = 0x0008u << 16; /* user clipping coordinate set */
                u[1] = 0u;
                u[2] = 0u;
                u[3] = (uint32_t)(uint16_t)x0 << 16 | (uint16_t)y0;
                u[4] = 0u;
                u[5] = (uint32_t)(uint16_t)(x1 < WIDTH ? x1 : WIDTH - 1) << 16 | (uint16_t)(sy0 + (int32_t)run1 - 1);
                u[6] = 0u;
                u[7] = 0u;
            }

            /* The cells the run's rows lie in: a clipped run draws only
             * those (VDP1 spends time on clipped dots too). */
            const uint32_t cell_a = clipped ? run0 / 8u : 0u;
            const uint32_t cell_b = clipped ? (run1 - 1u) / 8u : v_cells - 1u;
            const uint32_t cells = cell_b - cell_a + 1u;
#ifdef SOR1_RENDER
            if (base_tile + h_cells * v_cells <= 2048u) {
                /* The loop below for a sprite that does not wrap the tiles, with steps
                 * in place of products: it was 10% of a frame. */
                const uint32_t col0 = sx0 < 0 ? (uint32_t)-sx0 / 8u : 0u;
                const uint32_t room = ((uint32_t)(WIDTH - sx0) + 7u) / 8u;
                uint32_t col1 = (kx + 7u) / 8u;
                if (col1 > room) col1 = room;
                if (col1 > col0 + (limit - n)) col1 = col0 + (limit - n);
                const uint32_t src_col = hflip ? h_cells - 1u - col0 : col0;
                const uint32_t step = (hflip ? 0u - v_cells : v_cells) << 18;
                uint32_t src = ((srca_base + (base_tile + src_col * v_cells + (vflip ? v_cells - 1u - cell_b : cell_a)) * 4u) << 16)
                               | 0x100u | (cells * 8u);
                uint32_t xy = (uint32_t)(sx0 + (int32_t)(col0 * 8u)) << 16 | (uint16_t)(sy0 + (int32_t)(cell_a * 8u));
                for (uint32_t col = col0; col < col1; col++) {
                    sor2_cmd_word_t *const c = cmds[n++];
                    c[0] = c0;
                    c[1] = c1;
                    c[2] = src;
                    c[3] = xy;
                    c[4] = t4;
                    c[5] = t5;
                    c[6] = t6;
                    c[7] = t7;
                    src += step;
                    xy += 8u << 16;
                }
                run0 = run1;
                continue;
            }
#endif
            for (uint32_t col = 0u; col < h_cells; col++) {
                const uint32_t src_col = hflip ? h_cells - 1u - col : col;
                const int32_t cx = sx0 + (int32_t)(col * 8u);
                if (cx <= -8 || cx >= WIDTH || col * 8u >= kx) {
                    continue;
                }
                const uint32_t col_tile = (base_tile + src_col * v_cells) & 0x07FFu;
                const uint32_t xa = (uint32_t)(uint16_t)cx << 16;
                if (col_tile + v_cells <= 2048u) {
                    if (n >= limit) {
                        break;
                    }
                    /* V flip turns the block of source cells as a whole. */
                    const uint32_t src_a = vflip ? v_cells - 1u - cell_b : cell_a;
                    sor2_cmd_word_t *const c = cmds[n++];
                    c[0] = c0;
                    c[1] = c1;
                    c[2] = (((srca_base + (col_tile + src_a) * 4u) & 0xFFFFu) << 16) | 0x100u | (cells * 8u);
                    c[3] = xa | (uint16_t)(sy0 + (int32_t)(cell_a * 8u));
                    c[4] = t4;
                    c[5] = t5;
                    c[6] = t6;
                    c[7] = t7;
                    continue;
                }
                for (uint32_t row = cell_a; row <= cell_b; row++) {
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
            run0 = run1;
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
