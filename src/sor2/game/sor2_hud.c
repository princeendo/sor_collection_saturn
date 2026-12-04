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
