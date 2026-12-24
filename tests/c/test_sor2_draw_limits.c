/*
 * sor2_draw_sprites' VDP1 commands, drawn by a small VDP1 model (normal
 * sprites, user clip rectangles, system clip 320 x 224; later commands
 * over earlier ones, every dot opaque), against md_render's sprite rules
 * (the first sprite in link order wins a dot; with the line limit, a line
 * takes 20 sprites and 320 sprite dots). Each sprite gets its own 16
 * tiles, so a command's source address names the sprite behind each dot.
 * Random sprite tables, H40, Smooth and Original.
 */
#include <stdio.h>
#include <string.h>

#include "../../src/sor2/render/sor2_draw.h"

enum { W = 320, H = 224, SRCA = 0x0400u };

static uint32_t g_seed = 99u;
static uint32_t next(void) {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

static int16_t g_want[H][W], g_got[H][W];

/* md_render_frame's sprite pass with every dot opaque (owner: SAT entry). */
static void reference(bool limit) {
    memset(g_want, 0xFF, sizeof g_want);
    for (int y = 0; y < H; y++) {
        unsigned n = 0u, px = 0u, idx = 0u;
        for (unsigned step = 0; step < 80u; step++) {
            const uint16_t *e = &sor2_tables.sat[idx * 4u];
            const int sy = y - ((int)(e[0] & 0x3FFu) - 128);
            const int hgt = (int)((((e[1] >> 8) & 3u) + 1u) * 8u);
            const int wd = (int)((((e[1] >> 10) & 3u) + 1u) * 8u);
            if (sy >= 0 && sy < hgt) {
                if ((limit && n >= 20u) || (e[3] & 0x1FFu) == 0u) break;
                n++;
                const int sx0 = (int)(e[3] & 0x1FFu) - 128;
                for (int dx = 0; dx < wd; dx++) {
                    if (limit && px >= 320u) break;
                    px++;
                    const int x = sx0 + dx;
                    if (x >= 0 && x < W && g_want[y][x] < 0) g_want[y][x] = (int16_t)idx;
                }
            }
            const unsigned link = e[1] & 0x7Fu;
            if (link == 0u || link >= 80u) break;
            idx = link;
        }
    }
}

static void draw(sor2_cmd_word_t (*c)[8], uint16_t first, uint16_t end) {
    memset(g_got, 0xFF, sizeof g_got);
    int cx0 = 0, cy0 = 0, cx1 = W - 1, cy1 = H - 1;
    for (uint16_t i = first; i < end; i++) {
        const uint32_t ctrl = c[i][0] >> 16;
        if (ctrl == 0x0008u) {
            cx0 = (int16_t)(c[i][3] >> 16);
            cy0 = (int16_t)(c[i][3] & 0xFFFFu);
            cx1 = (int16_t)(c[i][5] >> 16);
            cy1 = (int16_t)(c[i][5] & 0xFFFFu);
            continue;
        }
        const bool clip = ((c[i][1] >> 16) & 0x0400u) != 0u;
        const uint32_t srca = c[i][2] >> 16;
        const uint32_t size = c[i][2] & 0xFFFFu;
        const int wd = (int)(((size >> 8) & 0x3Fu) * 8u), hgt = (int)(size & 0xFFu);
        const int x0 = (int16_t)(c[i][3] >> 16), y0 = (int16_t)(c[i][3] & 0xFFFFu);
        const int16_t owner = (int16_t)((((srca - SRCA) & 0xFFFFu) / 4u) / 16u);
        for (int y = y0; y < y0 + hgt; y++) {
            for (int x = x0; x < x0 + wd; x++) {
                if (x < 0 || x >= W || y < 0 || y >= H) continue;
                if (clip && (x < cx0 || x > cx1 || y < cy0 || y > cy1)) continue;
                g_got[y][x] = owner;
            }
        }
    }
}

int main(void) {
    static sor2_sprite_words_t w;
    static sor2_cmd_word_t cmds[4000][8];
    for (unsigned k = 0; k < 32u; k++) {
        w.head[k][0] = 0u; /* CTRL: normal sprite, jump next */
        w.head[k][1] = 0u;
    }
    unsigned bad = 0u, cut_rounds = 0u;
    for (unsigned round = 0; round < 600u; round++) {
        const bool original = (round & 1u) != 0u;
        /* Crowded tables: many sprites on few lines, so both limits bite. */
        const unsigned band = 16u + next() % 160u;
        for (unsigned i = 0; i < 80u; i++) {
            uint16_t *e = &sor2_tables.sat[i * 4u];
            e[0] = (uint16_t)(128u + band + next() % 48u - 24u);
            e[1] = (uint16_t)((next() & 0x0F00u) | (i + 1u < 80u ? i + 1u : 0u));
            e[2] = (uint16_t)((next() & 0x1800u) | (i * 16u)); /* flips, own tiles */
            e[3] = (uint16_t)(1u + next() % 470u);              /* never x = 0 */
#ifdef SOR1_RENDER
            if (next() % 40u == 0u) e[3] = 0u; /* a mask: test_sor1_draw_masks.c */
#endif
        }
        sor2_draw_original = original;
        const uint16_t end = sor2_draw_sprites(&w, true, SRCA, cmds, 0u, 4000u);
        reference(original);
        draw(cmds, 0u, end);
        if (memcmp(g_want, g_got, sizeof g_want) != 0) {
            if (bad++ < 5u) {
                for (int y = 0; y < H; y++)
                    for (int x = 0; x < W; x++)
                        if (g_want[y][x] != g_got[y][x]) {
                            printf("round %u (%s): dot %d,%d want %d got %d\n", round,
                                   original ? "Original" : "Smooth", x, y, g_want[y][x], g_got[y][x]);
                            y = H;
                            break;
                        }
            }
        }
        if (original) {
            reference(false);
            int16_t full[H][W];
            memcpy(full, g_want, sizeof full);
            reference(true);
            cut_rounds += memcmp(full, g_want, sizeof full) != 0;
        }
    }
    sor2_draw_original = false;
    printf("test_sor2_draw_limits: %u differ; the limits changed the picture in %u of 300 Original rounds\n",
           bad, cut_rounds);
    return bad == 0u && cut_rounds > 100u ? 0 : 1;
}
