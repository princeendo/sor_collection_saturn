/*
 * src/sor2/render/sor2_draw.c against the seed it was copied from
 * (saturn/port/sor2_render.c): random sprite and line scroll tables, both
 * H40 and H32, every line scroll mode, must give the same VDP1 commands and
 * the same line scroll.
 */
#include <stdio.h>
#include <string.h>

#include "../../saturn/port/sor2_render.h"
#include "../../src/sor2/render/sor2_draw.h"

static uint32_t g_seed = 12345u;
static uint32_t next(void) {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

int main(void) {
    static rnd_sprite_words_t wa;
    static sor2_sprite_words_t wb;
    static rnd_word_t ca[200][8];
    static sor2_cmd_word_t cb[200][8];
    static int32_t la[224], lb[224], ma[224], mb[224];
    unsigned bad = 0;
    for (unsigned round = 0; round < 2000u; round++) {
        for (unsigned i = 0; i < 320u; i++) {
            const uint16_t v = (uint16_t)next();
            sor2_render.sat[i] = v;
            sor2_tables.sat[i] = v;
        }
        /* Keep links mostly in range, so link chains are long. */
        for (unsigned i = 1; i < 320u; i += 4u) {
            const uint16_t v = (uint16_t)((sor2_tables.sat[i] & 0xFF00u) | (next() % 90u));
            sor2_render.sat[i] = v;
            sor2_tables.sat[i] = v;
        }
        for (unsigned i = 0; i < 512u; i++) {
            const uint16_t v = (uint16_t)next();
            sor2_render.hscroll[i] = v;
            sor2_tables.hscroll[i] = v;
        }
        for (unsigned i = 0; i < 32u; i++) {
            wa.head[i][0] = wb.head[i][0] = next();
            wa.head[i][1] = wb.head[i][1] = next();
        }
        for (unsigned i = 0; i < 4u; i++) wa.tail[i] = wb.tail[i] = next();
        memset(ca, 0, sizeof ca);
        memset(cb, 0, sizeof cb);
        const bool h40 = (round & 1u) != 0u;
        const uint16_t srca = (uint16_t)next();
        const uint16_t na = sor2_render_build_sprites(&wa, h40, srca, ca, 3u, 200u);
        const uint16_t nb = sor2_draw_sprites(&wb, h40, srca, cb, 3u, 200u);
        if (na != nb || memcmp(ca, cb, sizeof ca) != 0) {
            if (bad++ < 5u) printf("round %u: sprite commands differ (%u, %u)\n", round, na, nb);
        }
        const uint8_t mode = (uint8_t)(1u + round % 3u);
        const uint16_t mask = (round & 2u) != 0u ? 0x1FFu : 0x3FFu;
        sor2_render_line_scroll(mode, mask, la, ma);
        sor2_draw_line_scroll(mode, mask, lb, mb);
        if (memcmp(la, lb, sizeof la) != 0 || memcmp(ma, mb, sizeof ma) != 0) {
            if (bad++ < 5u) printf("round %u: line scroll differs\n", round);
        }
    }
    printf("test_sor2_draw: %u differ\n", bad);
    return bad == 0u ? 0 : 1;
}
