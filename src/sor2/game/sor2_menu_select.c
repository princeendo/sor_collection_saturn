/*
 * The character select screen before a game (M2.2b): the mode handler
 * $0069BE runs it a frame at a time with the players' select records at
 * $FFEF00 and $FFF000 (+$0C the character, 0-6 in twos; +$3A set once the
 * player has chosen). Drawing goes through the VDP ports in the
 * original's order and sizes.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    REC_KIND = 0x0Cu,      /* word: the character, 0-6 in twos */
    REC_REDRAW = 0x10u,    /* word: $FFFF to redraw the character */
    REC_CHOSEN = 0x3Au,    /* byte: nonzero once chosen */
    P1_CHOSEN = 0xFFFFEF3Au,
    P2_CHOSEN = 0xFFFFF03Au,
    GAME_MODE = 0xFFFFFC18u,     /* word: 0 one player, 1 two, 2 duel */
    SAME_KIND_OK = 0xFFFFFD11u,  /* byte: nonzero, both may take one character */
    SCREEN_MODE = 0xFFFFFC00u,   /* word: the main loop's mode */
    SCREEN_MODE_TITLE = 0x000Cu,
    FLAGS = 0xFFFFFC11u,         /* byte: bit 3 set while the screen is up */
    FLAG_SHOWN = 0x08u,
    CHOSE = 0xFFFFFC50u,         /* four bytes, one a character */
    BUTTON_LEFT = 0x04u,
    BUTTON_RIGHT = 0x08u,
    BUTTON_B = 0x10u,
    BUTTONS_CHOOSE = 0xA0u,      /* C or start */
    SOUND_MOVE = 0x0437u,
    SOUND_CHOOSE = 0x0438u,
    TEXT_EXIT1 = 0x0075E4u,      /* string records: "PRESS B BUTTON", "TO EXIT" */
    TEXT_EXIT2 = 0x0075F8u,
    TEXT_BLANK1 = 0x007608u,     /* their blanks */
    TEXT_BLANK2 = 0x00761Cu,
    BAR_ROWS = 0x007598u,        /* a character's five bars from + kind * 4 */
    BAR_TILE_HIGH = 0x8700u,
    BAR_ROW_STEP = 0x01000000u,
};

/* Has nobody chosen yet ($FFEF3A | $FFF03A == 0)? */
static bool none_chosen(void) { return (uint8_t)(sor2_r8(P1_CHOSEN) | sor2_r8(P2_CHOSEN)) == 0u; }

/* Is a two-player game's other record on the same character, where it may
 * not be ($006AAA, $006AEE)? */
static bool same_as_other(uint32_t self, uint32_t other) {
    return sor2_r16(GAME_MODE) != 0u && sor2_r8(SAME_KIND_OK) == 0u && sor2_r16(GAME_MODE) != 2u &&
           sor2_r16(self + REC_KIND) == sor2_r16(other + REC_KIND);
}

/*
 * @routine $006A0C
 *
 * One player's turn on the select screen, the record `self` (A2) with the
 * other player's `other` (A3) and the buttons pressed this frame
 * `pressed` (D7.B, $FFFC09 or $FFFC0B). In a duel ($FC18 = 2) it shows
 * "PRESS B BUTTON TO EXIT" while nobody has chosen, else blanks it. A
 * player who has chosen only takes B, which takes the choice back. B
 * while nobody has chosen in a duel returns to the title ($FC00 = $0C).
 * Right and left step the character (sound $0437) and mark it for
 * redrawing, past the other player's in a two-player game unless both may
 * take one; C or start chooses (sound $0438). Its callers ($0069DE,
 * $006A06) reload every register they read after it.
 */
void sor2_select_turn(uint32_t self, uint32_t other, uint8_t pressed) {
    if (sor2_r16(GAME_MODE) == 2u) {
        if (!none_chosen()) {
            sor2_draw_text_at(TEXT_BLANK1);
            sor2_draw_text_at(TEXT_BLANK2);
        } else {
            sor2_draw_text_at(TEXT_EXIT1);
            sor2_draw_text_at(TEXT_EXIT2);
        }
    }
    /* The original skips this test when nobody has chosen in a duel; self
     * is one of the two records, so its +$3A is clear then anyway. */
    if (sor2_r8(self + REC_CHOSEN) != 0u) {
        if ((pressed & BUTTON_B) != 0u) sor2_w8(self + REC_CHOSEN, 0u);
        return;
    }
    if ((pressed & BUTTON_B) != 0u && sor2_r16(GAME_MODE) == 2u && none_chosen()) {
        sor2_w16(SCREEN_MODE, SCREEN_MODE_TITLE);
        return;
    }
    if ((pressed & BUTTON_RIGHT) != 0u) {
        sor2_sound_request(SOUND_MOVE);
        do {
            sor2_w16(self + REC_REDRAW, 0xFFFFu);
            sor2_w16(self + REC_KIND, (uint16_t)(sor2_r16(self + REC_KIND) + 2u));
            if (sor2_r16(self + REC_KIND) == 8u) sor2_w16(self + REC_KIND, 0u);
        } while (same_as_other(self, other));
    }
    if ((pressed & BUTTON_LEFT) != 0u) {
        sor2_sound_request(SOUND_MOVE);
        do {
            sor2_w16(self + REC_REDRAW, 0xFFFFu);
            const uint16_t kind = (uint16_t)(sor2_r16(self + REC_KIND) - 2u);
            sor2_w16(self + REC_KIND, (kind & 0x8000u) != 0u ? 6u : kind);
        } while (same_as_other(self, other));
    }
    if ((pressed & BUTTONS_CHOOSE) != 0u) {
        sor2_w8(self + REC_CHOSEN, 0xFFu);
        sor2_sound_request(SOUND_CHOOSE);
    }
}

/*
 * @routine $0070EA
 *
 * A character's five stat bars, three tiles each: row r's pattern is the
 * byte at $7598 + kind * 4 + r (kind: D0.W, the character word), the
 * pattern's three tile bytes at `glyphs` (A2) + pattern * 4, each written
 * as $87xx; each row at the write command `cmd` (D5) plus r * $01000000.
 * Its callers ($0071CA, $00728C) reload every register they read after it.
 */
void sor2_draw_stat_bars(uint16_t kind, uint32_t glyphs, uint32_t cmd) {
    const uint32_t rows = BAR_ROWS + (uint32_t)(int32_t)(int16_t)(uint16_t)(kind << 2);
    for (unsigned r = 0; r < 5u; r++) {
        const uint16_t pattern = (uint16_t)(*sor2_data(rows + r, 1u) << 2);
        const uint8_t *tiles = sor2_data(glyphs + (uint32_t)(int32_t)(int16_t)pattern, 3u);
        sor2_vdp_ctrl32(cmd);
        for (unsigned i = 0; i < 3u; i++) sor2_vdp_data((uint16_t)(BAR_TILE_HIGH | tiles[i]));
        cmd += BAR_ROW_STEP;
    }
}

/*
 * @routine $007334
 *
 * Mark the character of the record `rec` (A0) at $FFFC50 + kind / 2 when
 * its player has chosen it, or when the screen is no longer up ($FC11 bit
 * 3 clear). A kind past 6 marks nothing. Its callers ($007298, $0072A8)
 * reload every register they read after it.
 */
void sor2_select_mark(uint32_t rec) {
    const uint16_t kind = sor2_r16(rec + REC_KIND);
    if (kind != 0u && kind != 2u && kind != 4u && kind != 6u) return;
    if (sor2_r8(rec + REC_CHOSEN) != 0u || (sor2_r8(FLAGS) & FLAG_SHOWN) == 0u) {
        sor2_w8(CHOSE + kind / 2u, 0xFFu);
    }
}
