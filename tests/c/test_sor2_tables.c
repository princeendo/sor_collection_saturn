/* SoR2's per-frame table snapshots, fed by the VDP take hook (EXP-0098). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "md_vdp.h"
#include "../../saturn/port/sor2_tables.h"

static uint8_t g_vram[MD_VRAM_SIZE];
static uint8_t g_src[0x800];

static void set_reg(md_vdp_t *vdp, uint8_t reg, uint8_t val) {
    md_vdp_ctrl_write16(vdp, (uint16_t)(0x8000u | ((uint16_t)reg << 8) | val));
}

/* H40, sprite table 0xD400, line scroll 0xD800 (as SoR2 sets them). */
static void setup(md_vdp_t *vdp) {
    md_vdp_init(vdp, g_vram, NULL, NULL);
    set_reg(vdp, 12, 0x81);
    set_reg(vdp, 5, 0x6A);
    set_reg(vdp, 13, 0x36);
    sor2_tables_reset();
    for (unsigned i = 0; i < sizeof(g_src); i++) {
        g_src[i] = (uint8_t)(i * 7u + 3u);
    }
}

static void test_tables_take_sprite_table(void) {
    md_vdp_t vdp;
    setup(&vdp);
    assert(sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    assert(memcmp(sor2_tables.sat, g_src, 640u) == 0);
    assert(sor2_tables.sat_changed);
    sor2_tables.sat_changed = false;
    assert(sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    assert(!sor2_tables.sat_changed);
}

static void test_tables_take_line_scroll(void) {
    md_vdp_t vdp;
    setup(&vdp);
    assert(sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xD800u, g_src, 1024u));
    assert(memcmp(sor2_tables.hscroll, g_src, 1024u) == 0);
    assert(sor2_tables.hs_changed && !sor2_tables.sat_changed);
}

static void test_tables_take_vsram_word(void) {
    md_vdp_t vdp;
    setup(&vdp);
    const uint8_t w[2] = { 0xF8u, 0x12u }; /* 0xF812: the VDP keeps 11 bits */
    assert(sor2_tables_take(&vdp, MD_VDP_TAKE_VSRAM, 6u, w, 2u));
    assert(sor2_tables.vsram[3] == 0x0012u);
    assert(sor2_tables.vs_changed);
}

static void test_tables_partial_overlap_declines(void) {
    md_vdp_t vdp;
    setup(&vdp);
    /* 64 bytes from 0xD3E0: the second half is the sprite table's start */
    assert(!sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xD3E0u, g_src, 64u));
    assert(memcmp(sor2_tables.sat, g_src + 32u, 32u) == 0);
    assert(sor2_tables.sat_changed);
    /* outside both tables: declined, nothing kept */
    sor2_tables.sat_changed = false;
    assert(!sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0x3000u, g_src, 64u));
    assert(!sor2_tables.sat_changed && !sor2_tables.hs_changed);
}

static void test_tables_follow_register_bases(void) {
    md_vdp_t vdp;
    setup(&vdp);
    set_reg(&vdp, 5, 0x7E); /* sprite table moves to 0xFC00 */
    assert(!sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 640u));
    assert(sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xFC00u, g_src, 640u));
}

static void test_tables_h32_sprite_table_size(void) {
    md_vdp_t vdp;
    setup(&vdp);
    set_reg(&vdp, 12, 0x00); /* H32: 64 sprites, 512 bytes */
    assert(sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xD400u, g_src, 512u));
    assert(!sor2_tables_take(&vdp, MD_VDP_TAKE_VRAM, 0xD600u, g_src, 128u));
}

int main(void) {
    test_tables_take_sprite_table();
    test_tables_take_line_scroll();
    test_tables_take_vsram_word();
    test_tables_partial_overlap_declines();
    test_tables_follow_register_bases();
    test_tables_h32_sprite_table_size();
    printf("ALL test_sor2_tables CHECKS PASSED\n");
    return 0;
}
