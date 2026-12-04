/*
 * The players' HUD: score, lives and health bar, drawn through the VDP
 * ports (M2.2b). Writes go through sor2_vdp_* in the original's order and
 * sizes.
 */
#include "sor2_game.h"

enum {
    FONT_BASE = 0xFFFFFC12u, /* word: the HUD's tile base (bits 12-15: palette) */
    OBJ_SCORE = 0x96u,       /* three BCD bytes, most significant first */
    OBJ_SCORE_DIRTY = 0x99u, /* nonzero: the score is to be redrawn */
    OBJ_HUD_CMD = 0x74u,     /* long: VDP write command of the player's HUD */
    TILE_BLANK = 0x3Bu,      /* a leading zero's tile */
    TILE_DIGIT0 = 0x30u,
    TILE_TALL0 = 0x5Cu,      /* the tall digits' first tiles, two a digit */
    OBJ_NAME = 0x78u,        /* the player's name, up to eight bytes */
    PANEL_NAME_LEN = 8u,
    OBJ_LIVES = 0x82u,       /* word */
    OBJ_FACE = 0x84u,        /* word: the face's first tile */
    OBJ_BAR_CELLS = 0x90u,   /* word: the bar's cells - 1 */
    BAR_MAX_CELLS = 12u,
    OBJ_HEALTH = 0xA8u,      /* word: eight a cell */
    OBJ_NEXT_LIFE = 0xB0u,   /* three BCD bytes, then the mark table offset */
    PALETTE_BITS = 0xF000u,
    TILE_BAR_EMPTY = 0x70u,  /* + base: a cell with no health */
    TILE_BAR_NONE = 0x0780u, /* past the bar */
    STAGE_TIMER = 0xFFFFFC3Cu,  /* BCD byte */
    NO_EXTRA_LIVES = 0xFFFFFCFEu, /* nonzero: no extra lives */
    EXTRA_LIFE_MARKS = 0x00A572u, /* longs: score mark and next offset */
    SOUND_EXTRA_LIFE = 0x0428u,
};

/*
 * @routine $001B3C
 *
 * Redraw the score of the player `self` (A2) when +$99 is set: clear it,
 * set the VDP address +$74 + $000C0000, and write the six BCD digits at
 * +$96 as tiles (digit + $30, + the base at $FFFC12), leading zeros as
 * blank tiles ($3B + base) but the last digit always drawn. Its callers
 * ($008A18, $00B518 and others) read no register or flag it leaves.
 */
void sor2_draw_score(uint32_t self) {
    if (sor2_r8(self + OBJ_SCORE_DIRTY) == 0u) return;
    sor2_w8(self + OBJ_SCORE_DIRTY, 0u);
    sor2_vdp_ctrl32(sor2_r32(self + OBJ_HUD_CMD) + 0x000C0000u);
    bool leading = true;
    for (unsigned i = 0; i < 6u; i++) {
        const uint8_t b = sor2_r8(self + OBJ_SCORE + i / 2u);
        const uint8_t digit = (i & 1u) == 0u ? (uint8_t)(b >> 4) : (uint8_t)(b & 0x0Fu);
        if (digit != 0u || i == 5u) leading = false;
        const uint16_t tile = leading ? TILE_BLANK : (uint16_t)(digit + TILE_DIGIT0);
        sor2_vdp_data((uint16_t)(tile + sor2_r16(FONT_BASE)));
    }
}

/*
 * @routine $001AFC
 *
 * Write the zero-terminated string at `str` (A0) to the VDP port `port`
 * (A1; $C00000 at every call site): each byte plus the tile base at
 * $FFFC12 as one word. Its callers ($00B7BE, $00FD18 and others, and the
 * routines that end with a JMP here) read only A1 afterwards, which it
 * does not change; the end of the string it leaves in A0 is not returned.
 */
void sor2_draw_text(uint32_t str, uint32_t port) {
    for (;;) {
        const uint8_t c = *sor2_data(str++, 1u);
        if (c == 0u) return;
        sor2_dev_write(port, (uint16_t)(c + sor2_r16(FONT_BASE)), 2u);
    }
}

/*
 * @routine $001B0C
 *
 * Draw one tall digit (two tiles, one above the other): the VDP's
 * auto-increment set to $80 (a row), the write command `cmd` (D1), the
 * tiles $5C + 2 * (digit & $F) and the one after, plus the base at
 * $FFFC12, then the auto-increment set back to 2. Its callers ($001CA6,
 * $001CC4) read none of the registers it leaves.
 */
void sor2_draw_tall_digit(uint16_t digit, uint32_t cmd) {
    sor2_vdp_ctrl(0x8F80u);
    sor2_vdp_ctrl32(cmd);
    const uint16_t tile = (uint16_t)((uint16_t)((digit & 0x0Fu) << 1) + TILE_TALL0 + sor2_r16(FONT_BASE));
    sor2_vdp_data(tile);
    sor2_vdp_data((uint16_t)(tile + 1u));
    sor2_vdp_ctrl(0x8F02u);
}
