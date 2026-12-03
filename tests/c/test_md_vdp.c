#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "md_render.h"
#include "md_vdp.h"

static uint8_t g_vram[MD_VRAM_SIZE];

typedef struct {
    uint16_t words[256];
} test_dma_src_t;

static uint16_t test_dma_read16(void *ctx, uint32_t addr) {
    const test_dma_src_t *src = (const test_dma_src_t *)ctx;
    uint32_t idx = (addr >> 1) & 0xFFu;
    return src->words[idx];
}

/* Direct-source DMA parity (EXP-0023): ROM and work RAM mapped as md_bus does. */
static uint8_t g_vram2[MD_VRAM_SIZE];
static uint8_t g_rom[0x20003];
static uint8_t g_wram[0x10000];

static uint16_t test_bus_read16(void *ctx, uint32_t addr) {
    (void)ctx;
    uint32_t a = addr & 0xFFFFFEu;
    if (a < 0x400000u) {
        uint8_t hi = (a < sizeof(g_rom)) ? g_rom[a] : 0xFFu;
        uint8_t lo = ((a + 1u) < sizeof(g_rom)) ? g_rom[a + 1u] : 0xFFu;
        return (uint16_t)(((uint16_t)hi << 8) | lo);
    }
    if (a >= 0xE00000u) {
        uint16_t off = (uint16_t)(a & 0xFFFEu);
        return (uint16_t)(((uint16_t)g_wram[off] << 8) | g_wram[off + 1u]);
    }
    return 0u;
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
    md_vdp_init(&vdp, g_vram, NULL, NULL);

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
    md_vdp_init(&vdp, g_vram, NULL, NULL);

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

    md_vdp_init(&vdp, g_vram, test_dma_read16, &dma_src);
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

    md_vdp_init(&vdp, g_vram, NULL, NULL);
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

    md_vdp_init(&vdp, g_vram, NULL, NULL);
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

static void dma_case(md_vdp_t *vdp, uint32_t src, uint16_t len, uint16_t dst, uint8_t step) {
    vdp_set_reg(vdp, 15, step);
    vdp_set_reg(vdp, 19, (uint8_t)(len & 0xFFu));
    vdp_set_reg(vdp, 20, (uint8_t)(len >> 8));
    vdp_set_reg(vdp, 21, (uint8_t)((src >> 1) & 0xFFu));
    vdp_set_reg(vdp, 22, (uint8_t)((src >> 9) & 0xFFu));
    vdp_set_reg(vdp, 23, (uint8_t)((src >> 17) & 0x7Fu));
    vdp_set_cmd(vdp, 0x21u, dst);
}

static void test_direct_dma_matches_callback(void) {
    static const struct {
        uint32_t src;
        uint16_t len;
        uint16_t dst;
        uint8_t step;
    } cases[] = {
        {0x000100u, 0x0040u, 0x0000u, 2u}, /* ROM to tiles */
        {0x01FFF0u, 0x0010u, 0xFBF0u, 2u}, /* 128 KiB source wrap, into the SAT */
        {0x020000u, 0x0008u, 0xFFF8u, 2u}, /* odd ROM end and past it, VRAM wrap */
        {0xFF0000u, 0x0200u, 0xFC00u, 2u}, /* work RAM, whole SAT */
        {0xFFFFF0u, 0x0010u, 0x4000u, 2u}, /* work RAM wrap */
        {0xFF8000u, 0x0020u, 0x2001u, 2u}, /* odd VRAM address: callback path */
        {0xFF8000u, 0x0020u, 0x3000u, 4u}, /* other step: callback path */
        {0x500000u, 0x0004u, 0x5000u, 2u}, /* unmapped: callback path */
        {0xFF0100u, 0x0300u, 0xFB00u, 2u}, /* across the SAT start and the VRAM wrap */
        {0xFFFE00u, 0x0180u, 0xFFF0u, 2u}, /* work RAM wrap and VRAM wrap in one run */
        {0x000000u, 0x0000u, 0x0020u, 2u}, /* length 0 = 65,536 words: every wrap twice */
        {0x01FFFEu, 0x0003u, 0xFDFEu, 2u}, /* single words around the SAT end */
    };
    for (uint32_t i = 0; i < sizeof(g_rom); i++) {
        g_rom[i] = (uint8_t)(i * 7u + (i >> 8));
    }
    for (uint32_t i = 0; i < sizeof(g_wram); i++) {
        g_wram[i] = (uint8_t)(i * 13u + 5u);
    }
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    assert(a != NULL && b != NULL);
    md_vdp_init(a, g_vram, test_bus_read16, NULL);
    md_vdp_init(b, g_vram2, test_bus_read16, NULL);
    b->dma_rom = g_rom;
    b->dma_rom_size = sizeof(g_rom);
    b->dma_wram = g_wram;
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        vdp_set_reg(v, 1, 0x54);
        vdp_set_reg(v, 12, 0x81);
        vdp_set_reg(v, 5, 0x7E); /* SATB = 0xFC00 */
    }
    for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
        dma_case(a, cases[c].src, cases[c].len, cases[c].dst, cases[c].step);
        dma_case(b, cases[c].src, cases[c].len, cases[c].dst, cases[c].step);
        assert(memcmp(g_vram, g_vram2, MD_VRAM_SIZE) == 0);
        assert(memcmp(a->sat, b->sat, sizeof(a->sat)) == 0);
        assert(memcmp(a->dirty_tiles, b->dirty_tiles, sizeof(a->dirty_tiles)) == 0);
        assert(memcmp(a->reg, b->reg, sizeof(a->reg)) == 0);
        assert(a->addr == b->addr && a->code == b->code);
        assert(a->sat_dirty == b->sat_dirty);
        assert(a->dma_bytes_total == b->dma_bytes_total);
        assert(a->dma_started_len == b->dma_started_len);
    }
    free(a);
    free(b);
}

/* A DMA from work RAM to colour RAM moved directly must equal the callback path (EXP-0050). */
static void test_direct_cram_dma_matches_callback(void) {
    static const struct {
        uint32_t src;
        uint16_t len;
        uint16_t dst;
        uint8_t step;
    } cases[] = {
        {0xFFEC00u, 0x0040u, 0x0000u, 2u}, /* the whole palette */
        {0xFF0100u, 0x0050u, 0x0010u, 2u}, /* past entry 63: the index wraps */
        {0xFFFFF0u, 0x0020u, 0x0040u, 2u}, /* work RAM wrap */
        {0xFF8000u, 0x0010u, 0xFFF0u, 2u}, /* the address register wraps */
        {0xFF8000u, 0x0010u, 0x0001u, 2u}, /* odd address */
        {0xFF8000u, 0x0010u, 0x0000u, 4u}, /* other step: callback path */
        {0x000100u, 0x0010u, 0x0020u, 2u}, /* from ROM: callback path */
    };
    for (uint32_t i = 0; i < sizeof(g_wram); i++) {
        g_wram[i] = (uint8_t)(i * 29u + 3u);
    }
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    assert(a != NULL && b != NULL);
    md_vdp_init(a, g_vram, test_bus_read16, NULL);
    md_vdp_init(b, g_vram2, test_bus_read16, NULL);
    b->dma_rom = g_rom;
    b->dma_rom_size = sizeof(g_rom);
    b->dma_wram = g_wram;
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        vdp_set_reg(v, 1, 0x54);
        vdp_set_reg(v, 12, 0x81);
    }
    for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
        for (int n = 0; n < 2; n++) {
            md_vdp_t *v = n ? b : a;
            v->cram_dirty = false;
            vdp_set_reg(v, 15, cases[c].step);
            vdp_set_reg(v, 19, (uint8_t)(cases[c].len & 0xFFu));
            vdp_set_reg(v, 20, (uint8_t)(cases[c].len >> 8));
            vdp_set_reg(v, 21, (uint8_t)((cases[c].src >> 1) & 0xFFu));
            vdp_set_reg(v, 22, (uint8_t)((cases[c].src >> 9) & 0xFFu));
            vdp_set_reg(v, 23, (uint8_t)((cases[c].src >> 17) & 0x7Fu));
            vdp_set_cmd(v, 0x23u, cases[c].dst); /* colour RAM write, DMA */
        }
        assert(memcmp(a->cram, b->cram, sizeof(a->cram)) == 0);
        assert(a->cram_dirty && b->cram_dirty);
        assert(memcmp(a->reg, b->reg, sizeof(a->reg)) == 0);
        assert(a->addr == b->addr && a->code == b->code);
        assert(a->dma_bytes_total == b->dma_bytes_total);
        assert(a->dma_started_len == b->dma_started_len && a->dma_started_type == b->dma_started_type);
        assert(memcmp(g_vram, g_vram2, MD_VRAM_SIZE) == 0);
    }
    /* The same palette again changes nothing: not dirty on either path. */
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        dma_case(v, 0xFFEC00u, 0x0040u, 0x0000u, 2u); /* (to VRAM: sets the registers) */
        v->cram_dirty = false;
        vdp_set_reg(v, 19, 0x40u);
        vdp_set_reg(v, 21, (uint8_t)((0xFFEC00u >> 1) & 0xFFu));
        vdp_set_reg(v, 22, (uint8_t)((0xFFEC00u >> 9) & 0xFFu));
        vdp_set_reg(v, 23, (uint8_t)((0xFFEC00u >> 17) & 0x7Fu));
        vdp_set_cmd(v, 0x23u, 0x0000u);
        v->cram_dirty = false;
        vdp_set_reg(v, 19, 0x40u);
        vdp_set_reg(v, 21, (uint8_t)((0xFFEC00u >> 1) & 0xFFu));
        vdp_set_reg(v, 22, (uint8_t)((0xFFEC00u >> 9) & 0xFFu));
        vdp_set_cmd(v, 0x23u, 0x0000u);
    }
    assert(!a->cram_dirty && !b->cram_dirty);
    assert(memcmp(a->cram, b->cram, sizeof(a->cram)) == 0);
    free(a);
    free(b);
}

/* md_vdp_data_write_vram must act exactly like md_vdp_data_write16 or decline. */
static void test_quick_vram_write_matches_general(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    assert(a != NULL && b != NULL);
    md_vdp_init(a, g_vram, test_bus_read16, NULL);
    md_vdp_init(b, g_vram2, test_bus_read16, NULL);
    static const struct {
        uint8_t code;
        uint16_t addr;
        uint8_t step;
        bool quick;
    } cases[] = {
        {0x01u, 0x1000u, 2u, true},  /* tiles */
        {0x01u, 0xFC00u, 2u, true},  /* into the sprite table */
        {0x01u, 0xFFFEu, 2u, true},  /* address wraps */
        {0x01u, 0x2000u, 1u, true},  /* odd step: every second write declines */
        {0x01u, 0x2001u, 2u, false}, /* odd address */
        {0x03u, 0x0000u, 2u, false}, /* CRAM */
        {0x05u, 0x0000u, 2u, false}, /* VSRAM */
    };
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        vdp_set_reg(v, 1, 0x54);
        vdp_set_reg(v, 12, 0x81);
        vdp_set_reg(v, 5, 0x7E);
    }
    uint32_t taken = 0u;
    for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
        for (int n = 0; n < 2; n++) {
            md_vdp_t *v = n ? b : a;
            vdp_set_reg(v, 15, cases[c].step);
            vdp_set_cmd(v, cases[c].code, cases[c].addr);
        }
        for (uint16_t i = 0; i < 40u; i++) {
            /* Repeat some values so unchanged words are covered too. */
            const uint16_t val = (uint16_t)(0x1234u + (i / 3u) * 0x0101u);
            md_vdp_data_write16(a, val);
            const bool quick = md_vdp_data_write_vram(b, val);
            if (!quick) {
                md_vdp_data_write16(b, val);
            }
            taken += quick ? 1u : 0u;
            assert(cases[c].quick || !quick);
            assert(memcmp(g_vram, g_vram2, MD_VRAM_SIZE) == 0);
            assert(memcmp(a->sat, b->sat, sizeof(a->sat)) == 0);
            assert(memcmp(a->dirty_tiles, b->dirty_tiles, sizeof(a->dirty_tiles)) == 0);
            assert(memcmp(a->cram, b->cram, sizeof(a->cram)) == 0);
            assert(memcmp(a->vsram, b->vsram, sizeof(a->vsram)) == 0);
            assert(a->addr == b->addr && a->code == b->code && a->pending == b->pending);
            assert(a->sat_dirty == b->sat_dirty && a->cram_dirty == b->cram_dirty);
        }
    }
    assert(taken == 3u * 40u + 20u);

    /* A pending fill is left to the general path. */
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        vdp_set_reg(v, 15, 1);
        vdp_set_reg(v, 19, 0x10);
        vdp_set_reg(v, 20, 0x00);
        vdp_set_reg(v, 23, 0x80);
        vdp_set_cmd(v, 0x21u, 0x3000u);
    }
    assert(a->dma_fill_pending && b->dma_fill_pending);
    assert(!md_vdp_data_write_vram(b, 0xAA00u));
    assert(b->dma_fill_pending);
    free(a);
    free(b);
}

/*
 * Fills skip or overwrite tiles known to hold one byte (EXP-0027): VRAM must
 * still match a plain byte model, and every changed tile must be dirty, with
 * fills, port writes and DMA copies interleaved.
 */
static uint8_t g_fill_model[MD_VRAM_SIZE];
static uint8_t g_fill_before[MD_VRAM_SIZE];

static uint32_t fill_rand(uint32_t *state) {
    *state = *state * 1103515245u + 12345u;
    return *state >> 8;
}

static void fill_check(const md_vdp_t *vdp) {
    assert(memcmp(vdp->vram, g_fill_model, MD_VRAM_SIZE) == 0);
    for (uint32_t tile = 0; tile < MD_VRAM_SIZE / 32u; tile++) {
        const bool changed =
            memcmp(g_fill_before + 32u * tile, g_fill_model + 32u * tile, 32u) != 0;
        const bool dirty = (vdp->dirty_tiles[tile >> 5] >> (tile & 31u)) & 1u;
        /* A fill's first word lands before the fill bytes replace it, so a
         * tile may be dirty with its bytes unchanged; never the reverse. */
        assert(dirty || !changed);
    }
    /* The sprite table cache (H40, SATB 0xFC00) follows VRAM. */
    for (uint32_t i = 0; i < 0x200u; i++) {
        const uint32_t a = 0xFC00u + 2u * i;
        assert(vdp->sat[i] == (uint16_t)((g_fill_model[a] << 8) | g_fill_model[a + 1u]));
    }
}

static void test_fill_known_tiles_match_model(void) {
    md_vdp_t vdp;
    uint32_t state = 27u;
    md_vdp_init(&vdp, g_vram, test_dma_read16, NULL);
    memset(g_fill_model, 0, sizeof(g_fill_model));
    vdp_set_reg(&vdp, 12, 0x81);
    vdp_set_reg(&vdp, 5, 0x7E); /* SATB = 0xFC00 */
    vdp_set_reg(&vdp, 1, 0x54);
    for (int op = 0; op < 1500; op++) {
        memcpy(g_fill_before, g_fill_model, MD_VRAM_SIZE);
        memset(vdp.dirty_tiles, 0, sizeof(vdp.dirty_tiles));
        const uint32_t kind = fill_rand(&state) % 4u;
        uint16_t addr = (uint16_t)(fill_rand(&state) & 0xFFFFu);
        if (kind == 0u || kind == 1u) {
            /* Fill, mostly tile aligned and long, with few distinct bytes. */
            if (kind == 0u) addr &= 0xFFE0u;
            if (fill_rand(&state) % 4u == 0u) addr = (uint16_t)(0xF800u + (addr & 0x7E0u));
            const uint32_t len = (kind == 0u) ? 32u * (1u + fill_rand(&state) % 96u)
                                              : 1u + fill_rand(&state) % 300u;
            const uint8_t inc = (fill_rand(&state) % 8u == 0u) ? 2u : 1u;
            const uint8_t byte = (uint8_t)(0x11u * (fill_rand(&state) % 3u));
            vdp_set_reg(&vdp, 15, inc);
            vdp_set_reg(&vdp, 19, (uint8_t)len);
            vdp_set_reg(&vdp, 20, (uint8_t)(len >> 8));
            vdp_set_reg(&vdp, 23, 0x80);
            vdp_set_cmd(&vdp, 0x21u, addr);
            const uint16_t lead = (uint16_t)(((uint16_t)byte << 8) | (fill_rand(&state) & 0xFFu));
            md_vdp_data_write16(&vdp, lead);
            /* The fill's first word goes to the target, then each byte. */
            const uint16_t even = addr & 0xFFFEu;
            const uint16_t stored = (addr & 1u)
                ? (uint16_t)(((lead & 0xFFu) << 8) | (lead >> 8)) : lead;
            g_fill_model[even] = (uint8_t)(stored >> 8);
            g_fill_model[(uint16_t)(even + 1u)] = (uint8_t)stored;
            uint16_t at = addr;
            for (uint32_t i = 0; i < len; i++) {
                g_fill_model[(uint16_t)(at ^ 1u)] = byte;
                at = (uint16_t)(at + inc);
            }
        } else if (kind == 2u) {
            /* Port writes of one tile's worth of words. */
            addr &= 0xFFFEu;
            vdp_set_reg(&vdp, 15, 2);
            vdp_set_cmd(&vdp, 0x01u, addr);
            const uint32_t words = 1u + fill_rand(&state) % 24u;
            for (uint32_t i = 0; i < words; i++) {
                const uint16_t v = (fill_rand(&state) % 2u) ? 0x1111u
                                                             : (uint16_t)fill_rand(&state);
                md_vdp_data_write16(&vdp, v);
                g_fill_model[addr] = (uint8_t)(v >> 8);
                g_fill_model[(uint16_t)(addr + 1u)] = (uint8_t)v;
                addr = (uint16_t)(addr + 2u);
            }
        } else {
            /* DMA copy within VRAM. */
            const uint16_t src = (uint16_t)fill_rand(&state);
            const uint32_t len = 1u + fill_rand(&state) % 200u;
            vdp_set_reg(&vdp, 15, 1);
            vdp_set_reg(&vdp, 19, (uint8_t)len);
            vdp_set_reg(&vdp, 20, 0);
            vdp_set_reg(&vdp, 21, (uint8_t)src);
            vdp_set_reg(&vdp, 22, (uint8_t)(src >> 8));
            vdp_set_reg(&vdp, 23, 0xC0);
            vdp_set_cmd(&vdp, 0x21u, addr);
            uint16_t from = src;
            uint16_t to = addr;
            for (uint32_t i = 0; i < len; i++) {
                g_fill_model[to] = g_fill_model[from];
                from = (uint16_t)(from + 1u);
                to = (uint16_t)(to + 1u);
            }
        }
        fill_check(&vdp);
    }
}

static void test_stream_aligned_and_odd_words(void) {
    _Alignas(4) static uint8_t vram_buf[MD_VRAM_SIZE];
    _Alignas(4) static const uint8_t src[10] = {
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA
    };
    _Alignas(4) static const uint8_t src_tail[6] = {
        0x11, 0x22, 0x33, 0x44, 0x55, 0xFF
    };
    md_vdp_t vdp;
    md_vdp_init(&vdp, vram_buf, NULL, NULL);
    vdp_set_reg(&vdp, 15, 2);
    vdp_set_cmd(&vdp, 0x01u, 0x0040u); /* tile 2, 4-byte aligned */
    assert(md_vdp_write_stream(&vdp, src, 6u));
    assert(memcmp(vram_buf + 0x0040u, src, 6u) == 0);
    assert((vdp.dirty_tiles[0] & (1u << 2)) != 0u);

    /* Identical write leaves dirty_tiles clear. */
    memset(vdp.dirty_tiles, 0, sizeof(vdp.dirty_tiles));
    vdp_set_cmd(&vdp, 0x01u, 0x0040u);
    assert(md_vdp_write_stream(&vdp, src, 6u));
    assert(vdp.dirty_tiles[0] == 0u);

    /* Changing only the trailing 16-bit word marks dirty_tiles. */
    vdp_set_cmd(&vdp, 0x01u, 0x0040u);
    assert(md_vdp_write_stream(&vdp, src_tail, 6u));
    assert(vram_buf[0x0045u] == 0xFFu);
    assert((vdp.dirty_tiles[0] & (1u << 2)) != 0u);
}

/* EXP-0097: 21 sprites on one line. The Genesis shows 20 (H40); the
 * renderer's option without the line limit shows the 21st too. */
static void test_render_all_sprites_shows_the_21st(void) {
    md_vdp_t vdp;
    uint8_t *rgb = (uint8_t *)calloc(320u * 224u * 3u, 1u);
    assert(rgb != NULL);
    memset(g_vram, 0, sizeof(g_vram));
    md_vdp_init(&vdp, g_vram, NULL, NULL);
    vdp_set_reg(&vdp, 1, 0x44);  /* display on */
    vdp_set_reg(&vdp, 2, 0x30);  /* NTAB = 0xC000 */
    vdp_set_reg(&vdp, 4, 0x07);  /* NTBB = 0xE000 */
    vdp_set_reg(&vdp, 5, 0x7E);  /* SATB = 0xFC00 */
    vdp_set_reg(&vdp, 7, 0x00);
    vdp_set_reg(&vdp, 12, 0x81); /* H40 */
    vdp_set_reg(&vdp, 13, 0x3E); /* HSCB = 0xF800 */
    vdp_set_reg(&vdp, 16, 0x01);
    vdp_set_reg(&vdp, 15, 2);
    vdp_set_cmd(&vdp, 0x03u, 0x0000u);
    md_vdp_data_write16(&vdp, 0x0246u); /* backdrop (109, 73, 36) */
    md_vdp_data_write16(&vdp, 0x000Eu); /* 1: red */
    write_solid_tile(&vdp, 1, 1);
    vdp_set_cmd(&vdp, 0x01u, 0xFC00u);
    for (uint16_t i = 0; i < 21u; i++) {
        md_vdp_data_write16(&vdp, (uint16_t)(128u + 96u));                 /* y: lines 96..103 */
        md_vdp_data_write16(&vdp, (uint16_t)(i < 20u ? i + 1u : 0u));      /* 1x1, link */
        md_vdp_data_write16(&vdp, 0x0001u);                                /* tile 1, pal 0 */
        md_vdp_data_write16(&vdp, (uint16_t)(128u + 10u + 10u * i));       /* x */
    }
    md_render_frame_opts(&vdp, rgb, true);
    assert_pixel(rgb, 320u, 200u, 100u, 255u, 0u, 0u);   /* 20th sprite drawn */
    assert_pixel(rgb, 320u, 210u, 100u, 109u, 73u, 36u); /* 21st dropped */
    md_render_frame_opts(&vdp, rgb, false);
    assert_pixel(rgb, 320u, 210u, 100u, 255u, 0u, 0u);   /* 21st drawn */
    free(rgb);
}

/* EXP-0097: the census counts data port reads by target and register 0
 * writes that turn horizontal interrupts on; without one nothing counts. */
static void test_census_counts_reads_and_hint(void) {
    md_vdp_t vdp;
    md_vdp_census_t census;
    memset(&census, 0, sizeof(census));
    md_vdp_init(&vdp, g_vram, NULL, NULL);
    assert(vdp.census == NULL);
    md_vdp_data_read16(&vdp); /* no census: nothing to count */
    vdp.census = &census;
    vdp_set_reg(&vdp, 15, 2);
    vdp_set_cmd(&vdp, 0x00u, 0x1000u);
    md_vdp_data_read16(&vdp);
    md_vdp_data_read16(&vdp);
    vdp_set_cmd(&vdp, 0x08u, 0x0000u);
    md_vdp_data_read16(&vdp);
    vdp_set_reg(&vdp, 0, 0x14);
    vdp_set_reg(&vdp, 0, 0x04);
    assert(census.vram_reads == 2u);
    assert(census.vsram_reads == 0u);
    assert(census.cram_reads == 1u);
    assert(census.hint_on == 1u);
}

/* EXP-0098: the take hook. A test hook that claims [lo, hi) of one target. */
typedef struct {
    unsigned calls;
    unsigned target;
    uint16_t addr;
    const uint8_t *src;
    uint32_t bytes;
    uint32_t max_bytes;
    uint8_t first[2];
    unsigned want_target;
    uint16_t lo, hi;
    bool accept;
} take_log_t;

static bool test_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes) {
    take_log_t *log = (take_log_t *)ctx;
    log->calls++;
    log->target = target;
    log->addr = addr;
    log->src = src;
    log->bytes = bytes;
    log->max_bytes = bytes > log->max_bytes ? bytes : log->max_bytes;
    log->first[0] = src[0];
    log->first[1] = bytes > 1u ? src[1] : 0u;
    return log->accept && target == log->want_target && addr >= log->lo &&
           (uint32_t)addr + bytes <= log->hi;
}

/* a: with the hook; b: without. Both direct-source, H40, SATB 0xD400. */
static void take_pair(md_vdp_t *a, md_vdp_t *b, take_log_t *log) {
    for (uint32_t i = 0; i < sizeof(g_wram); i++) {
        g_wram[i] = (uint8_t)(i * 13u + 5u);
    }
    memset(g_vram, 0, sizeof(g_vram));
    memset(g_vram2, 0, sizeof(g_vram2));
    md_vdp_init(a, g_vram, test_bus_read16, NULL);
    md_vdp_init(b, g_vram2, test_bus_read16, NULL);
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        v->dma_rom = g_rom;
        v->dma_rom_size = sizeof(g_rom);
        v->dma_wram = g_wram;
        vdp_set_reg(v, 1, 0x54);
        vdp_set_reg(v, 12, 0x81);
        vdp_set_reg(v, 5, 0x6A); /* SATB = 0xD400 */
    }
    a->take = test_take;
    a->take_ctx = log;
}

static void assert_same_end_state(const md_vdp_t *a, const md_vdp_t *b) {
    assert(memcmp(a->reg, b->reg, sizeof(a->reg)) == 0);
    assert(a->addr == b->addr && a->code == b->code);
    assert(a->dma_bytes_total == b->dma_bytes_total);
    assert(a->dma_started == b->dma_started);
    assert(a->dma_started_type == b->dma_started_type);
    assert(a->dma_started_len == b->dma_started_len);
}

static void test_take_claims_wram_dma_to_vram(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    dma_case(a, 0xFFEC80u, 320u, 0xD400u, 2u);
    dma_case(b, 0xFFEC80u, 320u, 0xD400u, 2u);
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_VRAM);
    assert(log.addr == 0xD400u && log.bytes == 640u && log.src == g_wram + 0xEC80u);
    for (uint32_t i = 0xD400u; i < 0xD680u; i++) {
        assert(g_vram[i] == 0u);
    }
    assert(memcmp(g_vram2 + 0xD400u, g_wram + 0xEC80u, 640u) == 0);
    for (size_t i = 0; i < sizeof(a->sat) / sizeof(a->sat[0]); i++) {
        assert(a->sat[i] == 0u);
    }
    assert_same_end_state(a, b);
    free(a);
    free(b);
}

static void test_take_declined_copies_as_before(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = false };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    dma_case(a, 0xFFEC80u, 320u, 0xD400u, 2u);
    dma_case(b, 0xFFEC80u, 320u, 0xD400u, 2u);
    assert(log.calls == 1u);
    assert(memcmp(g_vram, g_vram2, MD_VRAM_SIZE) == 0);
    assert(memcmp(a->sat, b->sat, sizeof(a->sat)) == 0);
    assert(a->sat_dirty == b->sat_dirty);
    assert_same_end_state(a, b);
    free(a);
    free(b);
}

static void test_take_data_port_word(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    vdp_set_reg(a, 15, 2);
    vdp_set_cmd(a, 0x01u, 0xD400u);
    md_vdp_data_write16(a, 0x1234u);
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_VRAM && log.addr == 0xD400u && log.bytes == 2u);
    assert(log.first[0] == 0x12u && log.first[1] == 0x34u);
    assert(g_vram[0xD400u] == 0u && g_vram[0xD401u] == 0u);
    assert(a->addr == 0xD402u);
    /* the quick path (md_bus's VRAM writes) offers the word too */
    assert(md_vdp_data_write_vram(a, 0x5678u));
    assert(log.calls == 2u && log.addr == 0xD402u && log.first[0] == 0x56u && log.first[1] == 0x78u);
    assert(g_vram[0xD402u] == 0u && a->addr == 0xD404u);
    free(a);
    free(b);
}

static void test_take_vsram_dma(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VSRAM, .lo = 0u, .hi = 80u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        vdp_set_reg(v, 15, 2);
        vdp_set_reg(v, 19, 40u);
        vdp_set_reg(v, 20, 0u);
        vdp_set_reg(v, 21, (uint8_t)((0xFFEBB0u >> 1) & 0xFFu));
        vdp_set_reg(v, 22, (uint8_t)((0xFFEBB0u >> 9) & 0xFFu));
        vdp_set_reg(v, 23, (uint8_t)((0xFFEBB0u >> 17) & 0x7Fu));
        vdp_set_cmd(v, 0x25u, 0x0000u);
    }
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_VSRAM);
    assert(log.addr == 0u && log.bytes == 80u && log.src == g_wram + 0xEBB0u);
    for (int i = 0; i < 40; i++) {
        assert(a->vsram[i] == 0u);
    }
    assert(b->vsram[0] != 0u);
    assert_same_end_state(a, b);
    free(a);
    free(b);
}

/* Final review: a VSRAM data port word reaches the hook (SoR2 rewrites VSRAM
 * $0000 after its DMA each frame). */
static void test_take_vsram_data_port_word(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VSRAM, .lo = 0u, .hi = 80u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    vdp_set_reg(a, 15, 2);
    vdp_set_cmd(a, 0x05u, 0x0002u);
    md_vdp_data_write16(a, 0x0123u);
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_VSRAM && log.addr == 2u && log.bytes == 2u);
    assert(log.first[0] == 0x01u && log.first[1] == 0x23u);
    assert(a->vsram[1] == 0u && a->addr == 4u);
    free(a);
    free(b);
}

/* EXP-0099: CRAM through the take hook. A CRAM DMA of `len` words from
 * work RAM `src` to CRAM byte `dest` on both VDPs of a pair. */
static void cram_dma_pair(md_vdp_t *a, md_vdp_t *b, uint32_t src, uint8_t len, uint16_t dest) {
    for (int n = 0; n < 2; n++) {
        md_vdp_t *v = n ? b : a;
        vdp_set_reg(v, 15, 2);
        vdp_set_reg(v, 19, len);
        vdp_set_reg(v, 20, 0u);
        vdp_set_reg(v, 21, (uint8_t)((src >> 1) & 0xFFu));
        vdp_set_reg(v, 22, (uint8_t)((src >> 9) & 0xFFu));
        vdp_set_reg(v, 23, (uint8_t)((src >> 17) & 0x7Fu));
        vdp_set_cmd(v, 0x23u, dest);
    }
}

static void test_take_cram_dma(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_CRAM, .lo = 0u, .hi = 128u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    cram_dma_pair(a, b, 0xFFEC00u, 64u, 0u);
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_CRAM);
    assert(log.addr == 0u && log.bytes == 128u && log.src == g_wram + 0xEC00u);
    for (int i = 0; i < 64; i++) {
        assert(a->cram[i] == 0u);
    }
    assert(!a->cram_dirty && b->cram_dirty);
    assert_same_end_state(a, b);
    free(a);
    free(b);
}

static void test_take_cram_data_port_word(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_CRAM, .lo = 0u, .hi = 128u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    vdp_set_reg(a, 15, 2);
    vdp_set_cmd(a, 0x03u, 0x0004u);
    md_vdp_data_write16(a, 0x0EEEu);
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_CRAM && log.addr == 4u && log.bytes == 2u);
    assert(log.first[0] == 0x0Eu && log.first[1] == 0xEEu);
    assert(a->cram[2] == 0u && !a->cram_dirty && a->addr == 6u);
    free(a);
    free(b);
}

/* A run past color 63 is not offered whole: word by word, at the color's
 * own address. */
static void test_take_cram_dma_wrap_declines(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_CRAM, .lo = 0u, .hi = 128u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    cram_dma_pair(a, b, 0xFFEC00u, 16u, 0x70u);
    assert(log.max_bytes == 2u && log.calls == 16u && log.addr == 0x0Eu);
    for (int i = 0; i < 64; i++) {
        assert(a->cram[i] == 0u);
    }
    assert_same_end_state(a, b);
    free(a);
    free(b);
}

/* EXP-0099: a store into VRAM that the take hook never sees, with the
 * bookkeeping of a DMA run (a renderer writing a claimed table back). */
static void test_store_vram_bypasses_take_and_marks_tiles(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0u, .hi = 0xF000u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    md_vdp_store_vram(a, 0x3000u, g_wram, 32u);
    assert(log.calls == 0u);
    assert(memcmp(g_vram + 0x3000u, g_wram, 32u) == 0);
    assert((a->dirty_tiles[384u >> 5] & (1u << (384u & 31u))) != 0u);
    md_vdp_store_vram(a, 0xD400u, g_wram + 0x100u, 8u);
    assert(a->sat[0] == (uint16_t)((g_wram[0x100] << 8) | g_wram[0x101]));
    assert(a->sat[3] == (uint16_t)((g_wram[0x106] << 8) | g_wram[0x107]));
    assert(a->sat_dirty);
    free(a);
    free(b);
}

/* Final review (EXP-0099): VRAM stores that are not offered to the hook
 * (ROM-sourced DMA runs, fills, VRAM copies, display-off bursts) are
 * reported to it as MD_VDP_TAKE_STORED with the stored bytes, so a
 * renderer's copy of a claimed table follows them. */
static void test_stored_offered_for_rom_dma(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    dma_case(a, 0x000100u, 32u, 0xD400u, 2u);
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_STORED);
    assert(log.addr == 0xD400u && log.bytes == 64u && log.src == g_vram + 0xD400u);
    assert(memcmp(g_vram + 0xD400u, g_rom + 0x100u, 64u) == 0);
    free(a);
    free(b);
}

static void test_stored_offered_for_fill(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    vdp_set_reg(a, 15, 1);
    vdp_set_reg(a, 19, 0x40);
    vdp_set_reg(a, 20, 0x00);
    vdp_set_reg(a, 23, 0x80);
    vdp_set_cmd(a, 0x21u, 0xD400u);
    md_vdp_data_write16(a, 0xAB00u);
    assert(log.target == MD_VDP_TAKE_STORED && log.addr == 0xD400u && log.bytes == 0x40u);
    assert(log.src == g_vram + 0xD400u && g_vram[0xD410u] == 0xABu);
    free(a);
    free(b);
}

static void test_stored_offered_for_stream(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    vdp_set_reg(a, 15, 2);
    vdp_set_cmd(a, 0x01u, 0xD400u);
    assert(md_vdp_write_stream(a, g_wram, 64u));
    assert(log.calls == 1u && log.target == MD_VDP_TAKE_STORED);
    assert(log.addr == 0xD400u && log.bytes == 64u && log.src == g_vram + 0xD400u);
    free(a);
    free(b);
}

static void test_stored_offered_for_vram_copy(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    g_vram[0x3000u] = 0x5Au;
    vdp_set_reg(a, 15, 1);
    vdp_set_reg(a, 19, 4u);
    vdp_set_reg(a, 20, 0u);
    vdp_set_reg(a, 21, 0x00u);
    vdp_set_reg(a, 22, 0x30u);
    vdp_set_reg(a, 23, 0xC0u);
    vdp_set_cmd(a, 0x30u, 0xD400u);
    assert(g_vram[0xD400u] == 0x5Au);
    assert(log.calls >= 1u && log.target == MD_VDP_TAKE_STORED && log.max_bytes <= 2u);
    assert(log.addr == 0xD402u && log.src == g_vram + 0xD402u);
    free(a);
    free(b);
}

/* EXP-0100: a claim window. VRAM words and stores outside [take_lo,
 * take_hi) are neither offered nor reported to the hook. */
static void test_take_window_filters_vram(void) {
    md_vdp_t *a = calloc(1, sizeof(*a));
    md_vdp_t *b = calloc(1, sizeof(*b));
    take_log_t log = { .want_target = MD_VDP_TAKE_VRAM, .lo = 0xD400u, .hi = 0xD680u, .accept = true };
    assert(a != NULL && b != NULL);
    take_pair(a, b, &log);
    assert(a->take_lo == 0u && a->take_hi == 0x10000u); /* all by default */
    a->take_lo = 0xD400u;
    a->take_hi = 0xD680u;
    vdp_set_reg(a, 15, 2);
    vdp_set_cmd(a, 0x01u, 0x3000u);
    md_vdp_data_write16(a, 0x1234u);
    assert(log.calls == 0u && g_vram[0x3000u] == 0x12u);
    assert(md_vdp_data_write_vram(a, 0x5678u));
    assert(log.calls == 0u && g_vram[0x3002u] == 0x56u);
    dma_case(a, 0x000100u, 32u, 0x4000u, 2u); /* ROM run outside: no report */
    assert(log.calls == 0u);
    vdp_set_cmd(a, 0x01u, 0xD400u);
    md_vdp_data_write16(a, 0x1234u);
    assert(log.calls == 1u && log.addr == 0xD400u);
    dma_case(a, 0x000100u, 32u, 0xD3F0u, 2u); /* overlapping: reported */
    assert(log.calls == 2u && log.target == MD_VDP_TAKE_STORED);
    free(a);
    free(b);
}

/* Final review: a VDP reset keeps the take hook and the census. */
static void test_reset_keeps_take_and_census(void) {
    md_vdp_t vdp;
    md_vdp_census_t census;
    take_log_t log = { 0 };
    md_vdp_init(&vdp, g_vram, NULL, NULL);
    vdp.take = test_take;
    vdp.take_ctx = &log;
    vdp.census = &census;
    md_vdp_reset(&vdp);
    assert(vdp.take == test_take && vdp.take_ctx == &log && vdp.census == &census);
}

int main(void) {
    test_stream_aligned_and_odd_words();
    test_fill_known_tiles_match_model();
    test_quick_vram_write_matches_general();
    test_direct_dma_matches_callback();
    test_direct_cram_dma_matches_callback();
    test_registers_and_getters();
    test_vram_cram_vsram_and_sat_mirror();
    test_dma_68k_fill_and_copy();
    test_status_and_hv();
    test_render_planes_window_scroll_and_sprites();
    test_render_all_sprites_shows_the_21st();
    test_census_counts_reads_and_hint();
    test_take_claims_wram_dma_to_vram();
    test_take_declined_copies_as_before();
    test_take_data_port_word();
    test_take_vsram_dma();
    test_take_vsram_data_port_word();
    test_reset_keeps_take_and_census();
    test_take_cram_dma();
    test_take_cram_data_port_word();
    test_take_cram_dma_wrap_declines();
    test_store_vram_bypasses_take_and_marks_tiles();
    test_stored_offered_for_rom_dma();
    test_stored_offered_for_fill();
    test_stored_offered_for_stream();
    test_stored_offered_for_vram_copy();
    test_take_window_filters_vram();
    printf("ALL test_md_vdp CHECKS PASSED\n");
    return 0;
}
