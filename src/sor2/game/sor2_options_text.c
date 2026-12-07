/*
 * The options screen's text (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OPT_CURSOR = 0xFFFFA900u, /* word: the line the cursor is on */
    OPT_EXTRA = 0xFFFFA902u,  /* word: nonzero shows the sixth line */
    OPT_LEVEL = 0xFFFFFD04u,  /* word: the difficulty, an 8-byte record each */
    OPT_ITEM1 = 0xFFFFFD06u,  /* words $FD06-$FD0E: the other settings */
    TEXT_ATTR = 0xFFFFFC12u,  /* word: the tile base text is drawn with */
    ATTR_PLAIN = 0x8760u,
    ATTR_DIM = 0xA760u,
    VALUES = 0x00FF7Eu,       /* 4-byte value names */
    VDP_DATA = 0xC00000u,
};

/* The next line: plain on the cursor's line (the count reaches 0), dim on
 * the others. */
static void next_line(uint16_t *count) {
    sor2_w16(TEXT_ATTR, ATTR_PLAIN);
    *count = (uint16_t)(*count - 1u);
    if (*count != 0u) sor2_w16(TEXT_ATTR, ATTR_DIM);
}

/* A setting's value: the VDP command at `cmd_at`, then the name of value
 * `v` (+ `bias`) from VALUES. */
static void draw_value(uint32_t cmd_at, uint16_t v) {
    sor2_vdp_ctrl32(sor2_be32(sor2_data(cmd_at, 4u)));
    sor2_draw_text(VALUES + (uint32_t)(int32_t)(int16_t)(uint16_t)(v << 2), VDP_DATA);
}

/*
 * @routine $00FC9E
 *
 * Draw the options screen's lines ($001AF2 with the records at $FE2C,
 * $FE38, $FE9E + 8 * the difficulty $FD04, $FE44, $FE50, $FE5C, $FE68,
 * $FE74 and $FE80) and the settings' values (the VDP command at $FE8A,
 * $FE8E, $FE92, $FE96, $FE9A, then the 4-byte name at $FF7E + 4 * the
 * value, $001AFC; $FD06 and $FD0E count from 1). The title is plain
 * ($FFFC12 = $8760); each line after it is plain when it is the cursor's
 * ($FFA900) and dim ($A760) otherwise. The sixth line and its value only
 * when $FFA902 is nonzero. Its callers ($00F92C, $00FC80) read no
 * register it leaves.
 */
void sor2_options_draw(void) {
    uint16_t count = (uint16_t)(sor2_r16(OPT_CURSOR) + 1u);
    sor2_w16(TEXT_ATTR, ATTR_PLAIN);
    sor2_draw_text_at(0x00FE2Cu);
    next_line(&count);
    sor2_draw_text_at(0x00FE38u);
    sor2_draw_text_at(0x00FE9Eu + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r16(OPT_LEVEL) << 3));
    next_line(&count);
    sor2_draw_text_at(0x00FE44u);
    draw_value(0x00FE8Au, (uint16_t)(sor2_r16(OPT_ITEM1) + 1u));
    next_line(&count);
    sor2_draw_text_at(0x00FE50u);
    draw_value(0x00FE8Eu, sor2_r16(OPT_ITEM1 + 2u));
    next_line(&count);
    sor2_draw_text_at(0x00FE5Cu);
    draw_value(0x00FE92u, sor2_r16(OPT_ITEM1 + 4u));
    next_line(&count);
    sor2_draw_text_at(0x00FE68u);
    draw_value(0x00FE96u, sor2_r16(OPT_ITEM1 + 6u));
    next_line(&count);
    if (sor2_r16(OPT_EXTRA) != 0u) {
        sor2_draw_text_at(0x00FE74u);
        draw_value(0x00FE9Au, (uint16_t)(sor2_r16(OPT_ITEM1 + 8u) + 1u));
    }
    next_line(&count);
    sor2_draw_text_at(0x00FE80u);
}
