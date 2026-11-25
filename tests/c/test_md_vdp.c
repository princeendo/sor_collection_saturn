#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "md_render.h"
#include "md_vdp.h"

typedef struct {
    uint16_t words[256];
} test_dma_src_t;

static uint16_t test_dma_read16(void *ctx, uint32_t addr) {
    const test_dma_src_t *src = (const test_dma_src_t *)ctx;
    uint32_t idx = (addr >> 1) & 0xFFu;
    return src->words[idx];
}

static void vdp_set_reg(md_vdp_t *vdp, uint8_t reg, uint8_t val) {
    md_vdp_ctrl_write16(vdp, (uint16_t)(0x8000u | ((uint16_t)reg << 8) | val));
}

static void vdp_set_cmd(md_vdp_t *vdp, uint8_t code, uint16_t addr) {
    uint16_t w0 = (uint16_t)(((uint16_t)(code & 0x03u) << 14) | (addr & 0x3FFFu));
    uint16_t w1 = (uint16_t)(((uint16_t)(code & 0x3Cu) << 2) | ((addr >> 14) & 0x03u));
    md_vdp_ctrl_write16(vdp, w0);
    md_vdp_ctrl_write16(vdp, w1);
}

static void write_solid_tile(md_vdp_t *vdp, uint16_t tile_idx, uint8_t color_idx) {
    uint16_t base = (uint16_t)(tile_idx * 32u);
    uint8_t byte_val = (uint8_t)(((color_idx & 0x0Fu) << 4) | (color_idx & 0x0Fu));
    uint16_t word_val = (uint16_t)(((uint16_t)byte_val << 8) | byte_val);

    vdp_set_reg(vdp, 15, 2);
    vdp_set_cmd(vdp, 0x01u, base);
    for (int i = 0; i < 16; i++) {
        md_vdp_data_write16(vdp, word_val);
    }
}

static void write_quadrant_tile(md_vdp_t *vdp, uint16_t tile_idx) {
    /* Top-left=1, Top-right=2, Bottom-left=3, Bottom-right=4 */
    uint16_t base = (uint16_t)(tile_idx * 32u);
    vdp_set_reg(vdp, 15, 2);
    vdp_set_cmd(vdp, 0x01u, base);
    for (int row = 0; row < 8; row++) {
        uint16_t left = (row < 4) ? 0x1111u : 0x3333u;
        uint16_t right = (row < 4) ? 0x2222u : 0x4444u;
        md_vdp_data_write16(vdp, left);
        md_vdp_data_write16(vdp, right);
    }
}

static void assert_pixel_at(const uint8_t *rgb,
                            uint16_t width,
                            uint16_t x,
                            uint16_t y,
                            uint8_t r,
                            uint8_t g,
                            uint8_t b,
                            int line) {
    const uint8_t *p = &rgb[((uint32_t)y * width + x) * 3u];
    if (p[0] != r || p[1] != g || p[2] != b) {
        fprintf(stderr,
                "Pixel mismatch at line %d (%u,%u): got (%u,%u,%u), expected (%u,%u,%u)\n",
                line, x, y, p[0], p[1], p[2], r, g, b);
        abort();
    }
}
#define assert_pixel(rgb, width, x, y, r, g, b) \
    assert_pixel_at((rgb), (width), (x), (y), (r), (g), (b), __LINE__)

static void test_registers_and_getters(void) {
    md_vdp_t vdp;
    md_vdp_init(&vdp, NULL, NULL);

    vdp_set_reg(&vdp, 1, 0x44);  /* Display on, V28 */
    vdp_set_reg(&vdp, 2, 0x30);  /* NTAB = 0xC000 */
    vdp_set_reg(&vdp, 3, 0x2A);  /* NTWB: H40 masks & 0x3C -> 0xA000, H32 -> 0xA800 */
    vdp_set_reg(&vdp, 4, 0x07);  /* NTBB = 0xE000 */
    vdp_set_reg(&vdp, 5, 0x7F);  /* SATB: H40 masks & 0x7E -> 0xFC00, H32 -> 0xFE00 */
    vdp_set_reg(&vdp, 12, 0x81); /* H40 */
    vdp_set_reg(&vdp, 13, 0x3E); /* HSCB = 0xF800 */

    assert(md_vdp_width(&vdp) == 320u);
    assert(md_vdp_height(&vdp) == 224u);
    assert(md_vdp_ntab(&vdp) == 0xC000u);
    assert(md_vdp_ntwb(&vdp) == 0xA000u);
    assert(md_vdp_ntbb(&vdp) == 0xE000u);
    assert(md_vdp_satb(&vdp) == 0xFC00u);
    assert(md_vdp_hscb(&vdp) == 0xF800u);

    vdp_set_reg(&vdp, 12, 0x00); /* H32 */
    vdp_set_reg(&vdp, 1, 0x4C);  /* Display on, V30 */
    assert(md_vdp_width(&vdp) == 256u);
    assert(md_vdp_height(&vdp) == 240u);
    assert(md_vdp_ntwb(&vdp) == 0xA800u);
    assert(md_vdp_satb(&vdp) == 0xFE00u);
}

static void test_vram_cram_vsram_and_sat_mirror(void) {
    md_vdp_t vdp;
    md_vdp_init(&vdp, NULL, NULL);

    vdp_set_reg(&vdp, 12, 0x81); /* H40 */
    vdp_set_reg(&vdp, 5, 0x7C);  /* SATB = 0xF800 */
    vdp_set_reg(&vdp, 15, 2);

    /* Control latch check: write first half, read ctrl clears pending */
    md_vdp_ctrl_write16(&vdp, 0x4000u);
    assert(vdp.pending);
    (void)md_vdp_ctrl_read16(&vdp);
    assert(!vdp.pending);

    /* VRAM write + read + dirty tile bit */
    vdp_set_cmd(&vdp, 0x01u, 0x0040u); /* tile 2 */
    md_vdp_data_write16(&vdp, 0x1234u);
    assert(vdp.vram[0x0040] == 0x12u);
    assert(vdp.vram[0x0041] == 0x34u);
    assert((vdp.dirty_tiles[0] & (1u << 2)) != 0u);
    assert((vdp.dirty_tiles[0] & (1u << 3)) == 0u);
    assert(!vdp.sat_dirty);

    vdp_set_cmd(&vdp, 0x00u, 0x0040u);
    assert(md_vdp_data_read16(&vdp) == 0x1234u);

    /* Odd-address VRAM write swaps bytes */
    vdp_set_cmd(&vdp, 0x01u, 0x0043u);
    md_vdp_data_write16(&vdp, 0xABCDu);
    assert(vdp.vram[0x0042] == 0xCDu);
    assert(vdp.vram[0x0043] == 0xABu);

    /* SAT mirroring */
    vdp_set_cmd(&vdp, 0x01u, 0xF808u);
    md_vdp_data_write16(&vdp, 0x0090u);
    md_vdp_data_write16(&vdp, 0x0501u);
    assert(vdp.sat_dirty);
    assert(vdp.sat[4] == 0x0090u);
    assert(vdp.sat[5] == 0x0501u);

    /* CRAM write/read with 0x0EEE mask */
    vdp_set_cmd(&vdp, 0x03u, 0x0004u);
    md_vdp_data_write16(&vdp, 0xFFFFu);
    assert(vdp.cram_dirty);
    assert(vdp.cram[2] == 0x0EEEu);
    vdp_set_cmd(&vdp, 0x08u, 0x0004u);
    assert(md_vdp_data_read16(&vdp) == 0x0EEEu);

    /* VSRAM write/read with 0x07FF mask & bounds check */
    vdp_set_cmd(&vdp, 0x05u, 0x0002u);
    md_vdp_data_write16(&vdp, 0xFFFFu);
    assert(vdp.vsram[1] == 0x07FFu);
    vdp_set_cmd(&vdp, 0x04u, 0x0002u);
    assert(md_vdp_data_read16(&vdp) == 0x07FFu);
}

static void test_dma_68k_fill_and_copy(void) {
    test_dma_src_t dma_src;
    md_vdp_t vdp;

    memset(&dma_src, 0, sizeof(dma_src));
    for (uint16_t i = 0; i < 16u; i++) {
        dma_src.words[i] = (uint16_t)(0x1000u + i);
    }

    md_vdp_init(&vdp, test_dma_read16, &dma_src);
    vdp_set_reg(&vdp, 12, 0x81); /* H40 */
    vdp_set_reg(&vdp, 5, 0x7E);  /* SATB = 0xFC00 */
    vdp_set_reg(&vdp, 15, 2);

    /* Verify DMA disabled when reg[1] bit 4 == 0 */
    vdp_set_reg(&vdp, 1, 0x44);
    vdp_set_reg(&vdp, 19, 4);
    vdp_set_reg(&vdp, 20, 0);
    vdp_set_reg(&vdp, 21, 0);
    vdp_set_reg(&vdp, 22, 0);
    vdp_set_reg(&vdp, 23, 0);
    vdp_set_cmd(&vdp, 0x21u, 0xFC00u);
    assert(vdp.dma_bytes_total == 0u);

    /* Enable DMA and run 68k->VDP DMA into SAT */
    vdp_set_reg(&vdp, 1, 0x54); /* Display on + DMA enable */
    vdp_set_reg(&vdp, 19, 8);
    vdp_set_reg(&vdp, 20, 0);
    vdp_set_reg(&vdp, 21, 0);
    vdp_set_reg(&vdp, 22, 0);
    vdp_set_reg(&vdp, 23, 0);
    vdp_set_cmd(&vdp, 0x21u, 0xFC00u);
    assert(vdp.dma_bytes_total == 16u);
    assert(vdp.sat_dirty);
    for (uint16_t i = 0; i < 8u; i++) {
        assert(vdp.sat[i] == (uint16_t)(0x1000u + i));
    }

    /* DMA Fill */
    vdp_set_reg(&vdp, 15, 1);
    vdp_set_reg(&vdp, 19, 8);
    vdp_set_reg(&vdp, 20, 0);
    vdp_set_reg(&vdp, 23, 0x80);
    vdp_set_cmd(&vdp, 0x21u, 0x0800u);
    assert(vdp.dma_fill_pending);
    md_vdp_data_write16(&vdp, 0xAA55u);
    assert(!vdp.dma_fill_pending);
    for (uint16_t i = 0; i < 8u; i++) {
        assert(vdp.vram[0x0800u + i] == 0xAAu);
    }
    assert(vdp.vram[0x0808u] == 0x00u);

    /* DMA Copy */
    vdp_set_reg(&vdp, 15, 1);
    vdp_set_reg(&vdp, 19, 6);
    vdp_set_reg(&vdp, 20, 0);
    vdp_set_reg(&vdp, 21, 0x00);
    vdp_set_reg(&vdp, 22, 0x08); /* src = 0x0800 */
    vdp_set_reg(&vdp, 23, 0xC0); /* DMA copy */
    vdp_set_cmd(&vdp, 0x21u, 0x0900u);
    for (uint16_t i = 0; i < 6u; i++) {
        assert(vdp.vram[0x0900u + i] == 0xAAu);
    }
    assert(vdp.vram[0x0906u] == 0x00u);
}

static void test_status_and_hv(void) {
    md_vdp_t vdp;
    uint16_t st;

    md_vdp_init(&vdp, NULL, NULL);
    vdp.vint_pending = true;
    vdp.in_vblank = true;
    vdp.in_hblank = true;
    vdp.pal_mode = false;

    st = md_vdp_ctrl_read16(&vdp);
    assert((st & 0x0200u) != 0u); /* FIFO empty */
    assert((st & 0x0080u) != 0u); /* VInt pending */
    assert((st & 0x0008u) != 0u); /* VBlank */
    assert((st & 0x0004u) != 0u); /* HBlank */
    assert(vdp.vint_pending); /* F stays set until the 68000 acknowledges VInt. */

    vdp.vint_pending = false;
    st = md_vdp_ctrl_read16(&vdp);
    assert((st & 0x0080u) == 0u);
    assert((st & 0x0008u) != 0u);

    vdp.scanline = 100u;
    assert((md_vdp_hv_read16(&vdp, 100u) >> 8) == 100u);
    assert((md_vdp_hv_read16(&vdp, 400u) & 0xFFu) >= 0xE0u);
}

static void test_render_planes_window_scroll_and_sprites(void) {
    md_vdp_t vdp;
    uint8_t *rgb = (uint8_t *)calloc(320u * 224u * 3u, 1u);
    assert(rgb != NULL);

    md_vdp_init(&vdp, NULL, NULL);
    vdp_set_reg(&vdp, 2, 0x30);  /* NTAB = 0xC000 */
    vdp_set_reg(&vdp, 3, 0x28);  /* NTWB = 0xA000 */
    vdp_set_reg(&vdp, 4, 0x07);  /* NTBB = 0xE000 */
    vdp_set_reg(&vdp, 5, 0x7E);  /* SATB = 0xFC00 */
    vdp_set_reg(&vdp, 7, 0x00);  /* Backdrop = CRAM[0] */
    vdp_set_reg(&vdp, 11, 0x03); /* Line HScroll, Full VScroll */
    vdp_set_reg(&vdp, 12, 0x81); /* H40 */
    vdp_set_reg(&vdp, 13, 0x3E); /* HSCB = 0xF800 */
    vdp_set_reg(&vdp, 16, 0x01); /* 64x32 planes */
    vdp_set_reg(&vdp, 17, 0x00);
    vdp_set_reg(&vdp, 18, 0x02); /* Window top 2 rows (y = 0..15) */

    /* Palette 0: 0=black(0,0,0), 1=red(0x000E), 2=green(0x00E0), 3=blue(0x0E00), 4=white(0x0EEE) */
    vdp_set_reg(&vdp, 15, 2);
    vdp_set_cmd(&vdp, 0x03u, 0x0000u);
    md_vdp_data_write16(&vdp, 0x0246u); /* Backdrop: (109, 73, 36) */
    md_vdp_data_write16(&vdp, 0x000Eu); /* 1: Red */
    md_vdp_data_write16(&vdp, 0x00E0u); /* 2: Green */
    md_vdp_data_write16(&vdp, 0x0E00u); /* 3: Blue */
    md_vdp_data_write16(&vdp, 0x0EEEu); /* 4: White */

    /* Display disabled -> full backdrop */
    vdp_set_reg(&vdp, 1, 0x04);
    md_render_frame(&vdp, rgb);
    assert_pixel(rgb, 320u, 0u, 0u, 109u, 73u, 36u);
    assert_pixel(rgb, 320u, 319u, 223u, 109u, 73u, 36u);

    /* Enable display */
    vdp_set_reg(&vdp, 1, 0x44);

    /* Build tiles */
    write_solid_tile(&vdp, 1, 1); /* solid red */
    write_solid_tile(&vdp, 2, 2); /* solid green */
    write_solid_tile(&vdp, 3, 3); /* solid blue */
    write_solid_tile(&vdp, 4, 4); /* solid white */
    write_quadrant_tile(&vdp, 5); /* 4 quadrants */

    /* Window at (0,0): tile 4 (white) */
    vdp_set_cmd(&vdp, 0x01u, 0xA000u);
    md_vdp_data_write16(&vdp, 0x0004u);

    /* Plane B at (0,0): tile 2 (green, low prio), at (1,0): tile 2 (green, high prio) */
    vdp_set_cmd(&vdp, 0x01u, 0xE000u + 2u * 64u * 2u); /* row 2 */
    md_vdp_data_write16(&vdp, 0x0002u);                 /* col 0: low green */
    md_vdp_data_write16(&vdp, 0x8002u);                 /* col 1: high green */

    /* Plane A at row 2: col 0 = low red, col 1 = low red, col 2 = high red, col 3 = H+V flipped quadrant */
    vdp_set_cmd(&vdp, 0x01u, 0xC000u + 2u * 64u * 2u);
    md_vdp_data_write16(&vdp, 0x0001u); /* col 0: low red */
    md_vdp_data_write16(&vdp, 0x0001u); /* col 1: low red (loses to high Plane B green!) */
    md_vdp_data_write16(&vdp, 0x8001u); /* col 2: high red */
    md_vdp_data_write16(&vdp, 0x1805u); /* col 3: H+V flipped quadrant tile 5 */

    /* Sprite 0: 1x1 low-prio blue at screen (0, 16) -> beats low Plane A red at col 0, loses to high Plane B green at col 1 */
    vdp_set_cmd(&vdp, 0x01u, 0xFC00u);
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 16u)); /* Y */
    md_vdp_data_write16(&vdp, 0x0001u);                /* 1x1, link -> 1 */
    md_vdp_data_write16(&vdp, 0x0003u);                /* low-prio blue */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 0u));  /* X */

    /* Sprite 1: 1x1 high-prio blue at screen (8, 16) -> beats high Plane B green */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 16u));
    md_vdp_data_write16(&vdp, 0x0002u); /* link -> 2 */
    md_vdp_data_write16(&vdp, 0x8003u); /* high-prio blue */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 8u));

    /* Sprite 2: 1x1 low-prio blue at screen (16, 16) -> loses to high Plane A red */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 16u));
    md_vdp_data_write16(&vdp, 0x0003u); /* link -> 3 */
    md_vdp_data_write16(&vdp, 0x0003u);
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 16u));

    /* Sprite 3: xpos == 0 line mask on y=40, followed by Sprite 4 on y=40 */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 40u));
    md_vdp_data_write16(&vdp, 0x0004u); /* link -> 4 */
    md_vdp_data_write16(&vdp, 0x8003u);
    md_vdp_data_write16(&vdp, 0x0000u); /* xpos == 0 */

    /* Sprite 4: 1x2 sprite spanning y=40..55 at x=64 (masked on y=40, visible on y=50!) */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 40u));
    md_vdp_data_write16(&vdp, 0x0100u); /* 1x2, link -> 0 (end) */
    md_vdp_data_write16(&vdp, 0x8003u); /* high-prio blue */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 64u));

    /* Line HScroll on y=17: shift Plane A right by 8 px */
    vdp_set_cmd(&vdp, 0x01u, (uint16_t)(0xF800u + 17u * 4u));
    md_vdp_data_write16(&vdp, 8u);
    md_vdp_data_write16(&vdp, 0u);

    md_render_frame(&vdp, rgb);

    /* Window at (0,0) -> white */
    assert_pixel(rgb, 320u, 0u, 0u, 255u, 255u, 255u);
    /* (0,16): low-prio sprite blue beats low Plane A red */
    assert_pixel(rgb, 320u, 0u, 16u, 0u, 0u, 255u);
    /* (8,16): high-prio sprite blue beats high Plane B green */
    assert_pixel(rgb, 320u, 8u, 16u, 0u, 0u, 255u);
    /* (16,16): high Plane A red beats low-prio sprite blue */
    assert_pixel(rgb, 320u, 16u, 16u, 255u, 0u, 0u);
    /* (24..31, 16..23): H+V flipped quadrant tile 5 -> top-left is original bottom-right (4=white), bottom-right is original top-left (1=red) */
    assert_pixel(rgb, 320u, 25u, 16u, 255u, 255u, 255u);
    assert_pixel(rgb, 320u, 30u, 22u, 255u, 0u, 0u);
    /* y=17 HScroll +8 on Plane A shifts col 1 (low red) to x=16 (loses to low-prio Sprite 2 blue)
       and shifts col 2 (high red) to x=24 (no sprite -> red!) */
    assert_pixel(rgb, 320u, 16u, 17u, 0u, 0u, 255u);
    assert_pixel(rgb, 320u, 24u, 17u, 255u, 0u, 0u);
    /* y=40 x=64 masked by xpos==0 -> backdrop; y=50 x=64 -> second tile of 1x2 sprite (tile 4 = white!) */
    assert_pixel(rgb, 320u, 64u, 40u, 109u, 73u, 36u);
    assert_pixel(rgb, 320u, 64u, 50u, 255u, 255u, 255u);

    /* 2x2 column-major sprite with H-flip + V-flip + palette 1, plus 2-cell VScroll */
    vdp_set_reg(&vdp, 11, 0x04); /* Full HScroll, 2-cell VScroll */
    vdp_set_cmd(&vdp, 0x03u, 0x0022u); /* CRAM[17] (pal 1, color 1) = yellow (0x00EE) */
    md_vdp_data_write16(&vdp, 0x00EEu);
    /* Tiles 6..9: 2x2 column-major: col0=(6=1,7=2), col1=(8=3,9=4) */
    write_solid_tile(&vdp, 6, 1);
    write_solid_tile(&vdp, 7, 2);
    write_solid_tile(&vdp, 8, 3);
    write_solid_tile(&vdp, 9, 4);

    /* Sprite 0 alone at (160, 80), 2x2, H+V flipped, pal 0, base tile 6 */
    vdp_set_cmd(&vdp, 0x01u, 0xFC00u);
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 80u));
    md_vdp_data_write16(&vdp, 0x0500u); /* 2x2 ((1<<10)|(1<<8)), link=0 */
    md_vdp_data_write16(&vdp, 0x9806u); /* high prio, H+V flip, tile 6 */
    md_vdp_data_write16(&vdp, (uint16_t)(128u + 160u));

    /* 2-cell VScroll: column 2 (x=32..47) shifts Plane A up by 16 px (y=0 -> py=16 -> row 2 col 4!) */
    vdp_set_cmd(&vdp, 0x01u, 0xC000u + (2u * 64u + 4u) * 2u);
    md_vdp_data_write16(&vdp, 0xA001u); /* pal 1, color 1 (yellow) */
    vdp_set_cmd(&vdp, 0x05u, 2u * 4u);  /* vsram[4] = col 2 Plane A */
    md_vdp_data_write16(&vdp, 16u);

    md_render_frame(&vdp, rgb);
    /* H+V flipped 2x2 sprite: top-left (160,80) gets tile 9 (white), bottom-right (168,88) gets tile 6 (red) */
    assert_pixel(rgb, 320u, 160u, 80u, 255u, 255u, 255u);
    assert_pixel(rgb, 320u, 168u, 88u, 255u, 0u, 0u);
    /* Window at y=0..15 overrides 2-cell VScroll at (32,0), while (32,16) is outside window -> un-scrolled row 2,
       wait: at y=16 with vscroll=16 -> py=32 (row 4). Test col 2 at y=20 with row 4 = yellow! */
    vdp_set_cmd(&vdp, 0x01u, 0xC000u + (4u * 64u + 4u) * 2u);
    md_vdp_data_write16(&vdp, 0xA001u);
    md_render_frame(&vdp, rgb);
    assert_pixel(rgb, 320u, 32u, 16u, 255u, 255u, 0u);

    free(rgb);
}

int main(void) {
    test_registers_and_getters();
    test_vram_cram_vsram_and_sat_mirror();
    test_dma_68k_fill_and_copy();
    test_status_and_hv();
    test_render_planes_window_scroll_and_sprites();
    printf("ALL test_md_vdp CHECKS PASSED\n");
    return 0;
}
