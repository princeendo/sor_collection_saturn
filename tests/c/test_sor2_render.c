/* SoR2's per-frame table snapshots, fed by the VDP take hook (EXP-0098). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "md_vdp.h"
#include "../../saturn/port/sor2_render.h"

static uint8_t g_vram[MD_VRAM_SIZE];
static uint8_t g_src[0x800];

/* Whether words[0..n) are src's big-endian (bus order) words. */
static int words_are(const uint16_t *words, const uint8_t *src, unsigned n) {
    for (unsigned i = 0; i < n; i++) {
        if (words[i] != (uint16_t)(((uint16_t)src[2u * i] << 8) | src[2u * i + 1u])) {
            return 0;
        }
    }
    return 1;
}

static void set_reg(md_vdp_t *vdp, uint8_t reg, uint8_t val) {
    md_vdp_ctrl_write16(vdp, (uint16_t)(0x8000u | ((uint16_t)reg << 8) | val));
}

/* H40, sprite table 0xD400, line scroll 0xD800 (as SoR2 sets them). */
static void setup(md_vdp_t *vdp) {
    md_vdp_init(vdp, g_vram, NULL, NULL);
    set_reg(vdp, 12, 0x81);
    set_reg(vdp, 5, 0x6A);
    set_reg(vdp, 13, 0x36);
    sor2_render_reset();
    for (unsigned i = 0; i < sizeof(g_src); i++) {
        g_src[i] = (uint8_t)(i * 7u + 3u);
    }
}

static void test_render_take_sprite_table(void) {
    md_vdp_t vdp;
    setup(&vdp);
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    assert(words_are(sor2_render.sat, g_src, 320u));
    assert(sor2_render.sat_changed);
    sor2_render.sat_changed = false;
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    assert(!sor2_render.sat_changed);
}

static void test_render_take_line_scroll(void) {
    md_vdp_t vdp;
    setup(&vdp);
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD800u, g_src, 1024u));
    assert(words_are(sor2_render.hscroll, g_src, 512u));
    assert(sor2_render.hs_changed && !sor2_render.sat_changed);
}

static void test_render_take_vsram_word(void) {
    md_vdp_t vdp;
    setup(&vdp);
    const uint8_t w[2] = { 0xF8u, 0x12u }; /* 0xF812: the VDP keeps 11 bits */
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VSRAM, 6u, w, 2u));
    assert(sor2_render.vsram[3] == 0x0012u);
    assert(sor2_render.vs_changed);
}

static void test_render_partial_overlap_declines(void) {
    md_vdp_t vdp;
    setup(&vdp);
    /* 64 bytes from 0xD3E0: the second half is the sprite table's start */
    assert(!sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD3E0u, g_src, 64u));
    assert(words_are(sor2_render.sat, g_src + 32u, 16u));
    assert(sor2_render.sat_changed);
    /* outside both tables: declined, nothing kept */
    sor2_render.sat_changed = false;
    assert(!sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0x3000u, g_src, 64u));
    assert(!sor2_render.sat_changed && !sor2_render.hs_changed);
}

static void test_render_follow_register_bases(void) {
    md_vdp_t vdp;
    setup(&vdp);
    set_reg(&vdp, 5, 0x7E); /* sprite table moves to 0xFC00 */
    assert(!sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xFC00u, g_src, 640u));
}

static void test_render_h32_sprite_table_size(void) {
    md_vdp_t vdp;
    setup(&vdp);
    set_reg(&vdp, 12, 0x00); /* H32: 64 sprites, 512 bytes */
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 512u));
    assert(!sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD600u, g_src, 128u));
}

static void test_render_words_are_values(void) {
    md_vdp_t vdp;
    setup(&vdp);
    const uint8_t b[4] = { 0x12u, 0x34u, 0x56u, 0x78u };
    (void)sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, b, 4u);
    assert(sor2_render.sat[0] == 0x1234u && sor2_render.sat[1] == 0x5678u);
    (void)sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD800u, b, 4u);
    assert(sor2_render.hscroll[0] == 0x1234u && sor2_render.hscroll[1] == 0x5678u);
}

static void test_render_cram_changed_bits(void) {
    md_vdp_t vdp;
    setup(&vdp);
    uint8_t c[128];
    for (unsigned i = 0; i < 128u; i++) {
        c[i] = (uint8_t)(0xF0u | i);
    }
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_CRAM, 0u, c, 128u));
    assert(sor2_render.cram[1] == (((0xF2u << 8) | 0xF3u) & 0x0EEEu));
    sor2_render.cram_changed[0] = 0u;
    sor2_render.cram_changed[1] = 0u;
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_CRAM, 0u, c, 128u));
    assert(sor2_render.cram_changed[0] == 0u && sor2_render.cram_changed[1] == 0u);
    const uint8_t w[2] = { 0x00u, 0x02u };
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_CRAM, 66u, w, 2u)); /* color 33 */
    assert(sor2_render.cram[33] == 0x0002u);
    assert(sor2_render.cram_changed[0] == 0u && sor2_render.cram_changed[1] == 0x2u);
}

/* ---- claims follow base moves (EXP-0099) ---- */

static void test_render_sync_bases_on_register_only_change(void) {
    md_vdp_t vdp;
    setup(&vdp);
    memset(g_vram, 0, sizeof(g_vram));
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    for (unsigned i = 0; i < 640u; i++) {
        g_vram[0xE000u + i] = (uint8_t)(0xA5u ^ i);
    }
    set_reg(&vdp, 5, 0x70); /* the sprite table moves to 0xE000, no VRAM write */
    sor2_render.sat_changed = false;
    sor2_render_sync_bases(&vdp);
    assert(sor2_render.satb == 0xE000u);
    assert(words_are(sor2_render.sat, g_vram + 0xE000u, 320u));
    assert(memcmp(g_vram + 0xD400u, g_src, 640u) == 0); /* the old table written back */
    assert(sor2_render.sat_changed);
    /* the line scroll claim did not move: nothing written for it */
    assert(g_vram[0xD800u] == 0u && !sor2_render.hs_changed);
}

static void test_render_h32_switch_resizes_claim(void) {
    md_vdp_t vdp;
    setup(&vdp);
    memset(g_vram, 0, sizeof(g_vram));
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    set_reg(&vdp, 12, 0x00); /* H32 */
    sor2_render_sync_bases(&vdp);
    assert(sor2_render.sat_bytes == 0x200u);
    assert(memcmp(g_vram + 0xD400u, g_src, 640u) == 0);
    assert(words_are(sor2_render.sat, g_src, 256u));
    assert(!sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD600u, g_src, 128u));
}

/* ---- the line scroll conversion (EXP-0099) ---- */

static int32_t g_ls_a[224];
static int32_t g_ls_b[224];

static int32_t ls_value(uint16_t w) {
    return (int32_t)((uint32_t)((0u - (w & 0x03FFu)) & 511u) << 16);
}

static void line_scroll_setup(void) {
    sor2_render_reset();
    for (unsigned i = 0; i < 512u; i++) {
        sor2_render.hscroll[i] = (uint16_t)(i * 3u);
    }
    sor2_render.hscroll[0] = 0u;
    sor2_render.hscroll[1] = 1u;
    sor2_render.hscroll[2] = 0x03FFu;
}

static void test_line_scroll_mode3(void) {
    line_scroll_setup();
    sor2_render_line_scroll(3u, 511u, g_ls_a, g_ls_b);
    assert(g_ls_a[0] == 0 && g_ls_b[0] == (511 << 16));
    assert(g_ls_a[1] == (1 << 16));
    for (unsigned y = 0; y < 224u; y++) {
        assert(g_ls_a[y] == ls_value(sor2_render.hscroll[2u * y]));
        assert(g_ls_b[y] == ls_value(sor2_render.hscroll[2u * y + 1u]));
    }
}

static void test_line_scroll_mode2_per_cell(void) {
    line_scroll_setup();
    sor2_render_line_scroll(2u, 511u, g_ls_a, g_ls_b);
    for (unsigned y = 0; y < 224u; y++) {
        assert(g_ls_a[y] == ls_value(sor2_render.hscroll[2u * (y & ~7u)]));
        assert(g_ls_b[y] == ls_value(sor2_render.hscroll[2u * (y & ~7u) + 1u]));
    }
}

static void test_line_scroll_mode1_repeats_8(void) {
    line_scroll_setup();
    sor2_render_line_scroll(1u, 255u, g_ls_a, g_ls_b);
    for (unsigned y = 0; y < 224u; y++) {
        const uint16_t wa = sor2_render.hscroll[2u * (y & 7u)];
        assert(g_ls_a[y] == (int32_t)((uint32_t)((0u - (wa & 0x03FFu)) & 255u) << 16));
    }
}

/* Final review (EXP-0099): a store the hook did not take (ROM DMA, fill,
 * copy, burst) refreshes the copy's overlap, and is never taken. */
static void test_render_stored_refreshes_copy(void) {
    md_vdp_t vdp;
    setup(&vdp);
    memset(g_vram, 0, sizeof(g_vram));
    assert(sor2_render_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    sor2_render.sat_changed = false;
    for (unsigned i = 0; i < 16u; i++) {
        g_vram[0xD3F8u + i] = (uint8_t)(0x40u + i);
    }
    assert(!sor2_render_take(&vdp, MD_VDP_TAKE_STORED, 0xD3F8u, g_vram + 0xD3F8u, 16u));
    assert(words_are(sor2_render.sat, g_vram + 0xD400u, 4u));
    assert(words_are(sor2_render.sat + 4u, g_src + 8u, 316u));
    assert(sor2_render.sat_changed && !sor2_render.hs_changed);
}

/* EXP-0100: the renderer narrows the VDP's claim window to its tables. */
static void test_render_sets_claim_window(void) {
    md_vdp_t vdp;
    setup(&vdp);
    vdp.take = sor2_render_take;
    vdp.take_ctx = &vdp;
    sor2_render_sync_bases(&vdp);
    assert(vdp.take_lo == 0xD400u && vdp.take_hi == 0xDC00u);
    set_reg(&vdp, 5, 0x70); /* sprite table at 0xE000 */
    sor2_render_sync_bases(&vdp);
    assert(vdp.take_lo == 0xD800u && vdp.take_hi == 0xE280u);
}

/* ---- the sprite command builder (EXP-0099) ---- */

static rnd_word_t g_cmds[600][8];
static rnd_sprite_words_t g_words;

static void builder_setup(void) {
    sor2_render_reset();
    memset(g_cmds, 0, sizeof(g_cmds));
    for (uint32_t k = 0; k < 32u; k++) {
        g_words.head[k][0] = 0xA0000000u | k;
        g_words.head[k][1] = 0xB0000000u | k;
    }
    for (uint32_t k = 0; k < 4u; k++) {
        g_words.tail[k] = 0xC0000000u | (k + 4u);
    }
}

/* Sprite i at screen x, y, w x h cells, linking to `link`. */
static void sprite(unsigned i, int x, int y, unsigned w, unsigned h, unsigned link, unsigned tile,
                   unsigned flags) {
    sor2_render.sat[i * 4u + 0u] = (uint16_t)(y + 128);
    sor2_render.sat[i * 4u + 1u] = (uint16_t)(((w - 1u) << 10) | ((h - 1u) << 8) | link);
    sor2_render.sat[i * 4u + 2u] = (uint16_t)(flags | tile);
    sor2_render.sat[i * 4u + 3u] = (uint16_t)(x + 128);
}

#define SRCA 0x2000u
#define HFLIP 0x0800u
static uint32_t word2(unsigned tile, unsigned height) {
    return ((uint32_t)((SRCA + tile * 4u) & 0xFFFFu) << 16) | 0x100u | height;
}
static uint32_t word3(int x, int y) {
    return ((uint32_t)(uint16_t)x << 16) | (uint16_t)y;
}

static void test_build_sprites_back_to_front(void) {
    builder_setup();
    sprite(0, 10, 20, 1, 1, 2, 1, 0);
    sprite(2, 30, 20, 1, 1, 1, 2, 0);
    sprite(1, 50, 20, 1, 1, 0, 3, 0);
    assert(sor2_render_build_sprites(&g_words, true, SRCA, g_cmds, 2, 514) == 5);
    assert(g_cmds[2][3] == word3(50, 20));
    assert(g_cmds[3][3] == word3(30, 20));
    assert(g_cmds[4][3] == word3(10, 20));
    assert(g_cmds[4][2] == word2(1, 8));
}

static void test_build_sprites_columns_and_hflip(void) {
    builder_setup();
    sprite(0, 40, 50, 3, 2, 0, 100, HFLIP);
    assert(sor2_render_build_sprites(&g_words, true, SRCA, g_cmds, 2, 514) == 5);
    assert(g_cmds[2][2] == word2(104, 16) && g_cmds[2][3] == word3(40, 50));
    assert(g_cmds[3][2] == word2(102, 16) && g_cmds[3][3] == word3(48, 50));
    assert(g_cmds[4][2] == word2(100, 16) && g_cmds[4][3] == word3(56, 50));
    assert(g_cmds[2][0] == 0xA0000001u && g_cmds[2][1] == 0xB0000001u);
    for (unsigned k = 4; k < 8u; k++) {
        assert(g_cmds[4][k] == (0xC0000000u | k));
    }
}

static void test_build_sprites_culls_offscreen(void) {
    builder_setup();
    sprite(0, 10, 224, 1, 1, 1, 1, 0);  /* below the screen */
    sprite(1, -32, 10, 4, 1, 2, 1, 0);  /* left of it */
    sprite(2, -12, 10, 2, 1, 0, 1, 0);  /* only the second column shows */
    assert(sor2_render_build_sprites(&g_words, true, SRCA, g_cmds, 2, 514) == 3);
    assert(g_cmds[2][3] == word3(-4, 10) && g_cmds[2][2] == word2(2, 8));
}

static void test_build_sprites_link_loop_stops(void) {
    builder_setup();
    sprite(0, 10, 10, 1, 1, 1, 1, 0);
    sprite(1, 20, 10, 1, 1, 0, 1, 0);
    /* 0 -> 1, and a link of 0 ends the list */
    assert(sor2_render_build_sprites(&g_words, true, SRCA, g_cmds, 2, 514) == 4);
    /* a real loop: 1 -> 2 -> 1 */
    builder_setup();
    sprite(0, 10, 10, 1, 1, 1, 1, 0);
    sprite(1, 20, 10, 1, 1, 2, 1, 0);
    sprite(2, 30, 10, 1, 1, 1, 1, 0);
    assert(sor2_render_build_sprites(&g_words, true, SRCA, g_cmds, 2, 514) == 5);
}

static void test_build_sprites_wrap_per_cell(void) {
    builder_setup();
    sprite(0, 10, 10, 1, 4, 0, 2046, 0);
    assert(sor2_render_build_sprites(&g_words, true, SRCA, g_cmds, 2, 514) == 6);
    assert(g_cmds[2][2] == word2(2046, 8) && g_cmds[2][3] == word3(10, 10));
    assert(g_cmds[3][2] == word2(2047, 8) && g_cmds[3][3] == word3(10, 18));
    assert(g_cmds[4][2] == word2(0, 8) && g_cmds[4][3] == word3(10, 26));
    assert(g_cmds[5][2] == word2(1, 8) && g_cmds[5][3] == word3(10, 34));
}

static void test_build_sprites_limit(void) {
    builder_setup();
    for (unsigned i = 0; i < 10u; i++) {
        sprite(i, (int)(10u * i), 10, 1, 1, i + 1u < 10u ? i + 1u : 0u, 1, 0);
    }
    assert(sor2_render_build_sprites(&g_words, true, SRCA, g_cmds, 2, 5) == 5);
}

int main(void) {
    test_render_sets_claim_window();
    test_render_stored_refreshes_copy();
    test_line_scroll_mode3();
    test_line_scroll_mode2_per_cell();
    test_line_scroll_mode1_repeats_8();
    test_render_sync_bases_on_register_only_change();
    test_render_h32_switch_resizes_claim();
    test_render_cram_changed_bits();
    test_build_sprites_back_to_front();
    test_build_sprites_columns_and_hflip();
    test_build_sprites_culls_offscreen();
    test_build_sprites_link_loop_stops();
    test_build_sprites_wrap_per_cell();
    test_build_sprites_limit();
    test_render_words_are_values();
    test_render_take_sprite_table();
    test_render_take_line_scroll();
    test_render_take_vsram_word();
    test_render_partial_overlap_declines();
    test_render_follow_register_bases();
    test_render_h32_sprite_table_size();
    printf("ALL test_sor2_render CHECKS PASSED\n");
    return 0;
}
