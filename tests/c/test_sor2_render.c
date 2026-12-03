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

int main(void) {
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
