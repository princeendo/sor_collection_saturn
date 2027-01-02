/*
 * The player select of a joining player (M2.2b): a state handler that the
 * dispatchers $00B44E and $00B4CC call through their state tables with
 * the player in A2, the other player in A1 and the buttons in D7.W. The
 * dispatchers go on to $001B3C and code that loads every register it
 * reads, so the handler returns nothing.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,       /* word: $36 and up, not in play */
    OBJ_KIND = 0x0Cu,        /* word: the character, 0-6 in twos */
    OBJ_BLINK = 0x3Au,       /* word: the prompt's blink count */
    OBJ_KOS = 0x4Cu,         /* word: K.O.s since the last join or continue */
    OBJ_NAME = 0x78u,        /* eight bytes */
    OBJ_HEALTH = 0x80u,      /* word */
    OBJ_LIVES = 0x82u,       /* word */
    OBJ_BAR_CELLS = 0x90u,   /* word: the bar's cells - 1 */
    OBJ_SCORE = 0x96u,       /* long: three BCD bytes and the redraw flag */
    OBJ_BAR_HEALTH = 0xA8u,  /* word */
    OBJ_NEXT_LIFE = 0xB0u,   /* long: the next extra-life mark */
    OBJ_VDP_CMD = 0x74u,     /* long: the HUD panel's VDP write command */
    STATE_LIMIT = 0x36u,
    SOUND_SELECT = 0x0437u,
    PLAYER1 = 0xFFFFEF00u,
    START_LIVES = 0xFFFFFD06u,  /* word */
    JOINED = 0xFFFFFC4Du,       /* byte: set when a player joins */
    SAME_KIND_OK = 0xFFFFFD11u, /* byte: nonzero, both may take one character */
    FIRST_MARK = 0x00A572u,     /* long: the first extra-life mark */
    NAMES = 0x0073B2u,          /* eight bytes a character; Japan's fourth at + $20 */
    FACES = 0x006D22u,          /* longs: a character's 64-word face tiles */
    IO_VERSION = 0xA10001u,     /* bit 7: an overseas console */
    SELECT_TEXT = 0x00B734u,    /* "SELECT PLAYER" */
    BLANK_TEXT = 0x00B5D0u,     /* spaces */
    VDP_DATA = 0x00C00000u,
};

/* The other player in play with the same character, and $FFFD11 clear:
 * the select steps on (the original's loops back to its step). */
static bool kind_taken(uint32_t self, uint32_t other) {
    return sor2_r8(SAME_KIND_OK) == 0u && sor2_r16(other + OBJ_KIND) == sor2_r16(self + OBJ_KIND);
}

/*
 * @routine $00B5E0
 *
 * The player `self` (A2) choosing a character, with the other player
 * `other` (A1) and the buttons `buttons` (D7.W). Any of bits 4-7: it
 * starts with health +$80 = $68, +$A8 = 0, the score long +$96 = 0, the
 * extra-life mark +$B0 from $00A572, +$4C = 0 and the lives +$82 from
 * $FFFD06, enters play ($007E9C), sets $FFFC4D and blanks the prompt.
 * Otherwise, with bit 2 (left) it requests sound $0437 and steps the kind
 * +$0C back by 2 (below 0: 6), again while the other player is in play
 * (state below $36, unsigned), $FFFD11 is clear and the kinds are equal;
 * when the other player is not in play the right button is not looked
 * at. With bit 3 (right), the same forwards (8: 0). Then +$90 = $0C, the
 * name (eight bytes at $0073B2 + kind * 4; on a Japanese console, version
 * bit 7 clear, kind 6's at + 8 more) to +$78, the 64 face words from the
 * long at $006D22 + kind * 2 to the VDP at $7E000003 (player 1, A2 =
 * $FFFFEF00) or $7E800003, the panel ($001CE8, bar tiles $87D0, $87DA),
 * and the blink count +$3A + 1: "SELECT PLAYER" while its bits 4-5 are
 * not both clear, else blank. The text goes to +$74 + $00FE0000.
 * Returns the A6 it leaves, which $00B4CC's caller passes on to the area
 * flow: past the face words (face + $80) when it drew the face, else the
 * caller's `a6`.
 */
uint32_t sor2_player_select(uint32_t self, uint32_t other, uint16_t buttons, uint32_t a6) {
    uint32_t text = BLANK_TEXT;
    if ((buttons & 0xF0u) != 0u) {
        sor2_w16(self + OBJ_HEALTH, 0x68u);
        sor2_w16(self + OBJ_BAR_HEALTH, 0u);
        sor2_w32(self + OBJ_SCORE, 0u);
        sor2_w32(self + OBJ_NEXT_LIFE, sor2_be32(sor2_data(FIRST_MARK, 4u)));
        sor2_w16(self + OBJ_KOS, 0u);
        sor2_w16(self + OBJ_LIVES, sor2_r16(START_LIVES));
        sor2_player_enter(self);
        sor2_w8(JOINED, 0xFFu);
    } else {
        bool right = true;
        if ((buttons & 0x04u) != 0u) {
            sor2_sound_request(SOUND_SELECT);
            for (;;) {
                const uint16_t kind = (uint16_t)(sor2_r16(self + OBJ_KIND) - 2u);
                sor2_w16(self + OBJ_KIND, (kind & 0x8000u) != 0u ? 6u : kind);
                if (sor2_r16(other + OBJ_STATE) >= STATE_LIMIT) {
                    right = false;
                    break;
                }
                if (!kind_taken(self, other)) break;
            }
        }
        if (right && (buttons & 0x08u) != 0u) {
            sor2_sound_request(SOUND_SELECT);
            do {
                const uint16_t kind = (uint16_t)(sor2_r16(self + OBJ_KIND) + 2u);
                sor2_w16(self + OBJ_KIND, kind == 8u ? 0u : kind);
            } while (sor2_r16(other + OBJ_STATE) < STATE_LIMIT && kind_taken(self, other));
        }
        const uint32_t face_cmd = self == PLAYER1 ? 0x7E000003u : 0x7E800003u;
        sor2_w16(self + OBJ_BAR_CELLS, 0x0Cu);
        const uint16_t kind2 = (uint16_t)(sor2_r16(self + OBJ_KIND) * 2u);
        const uint16_t kind4 = (uint16_t)(kind2 * 2u);
        uint32_t names = NAMES;
        if ((sor2_dev_read(IO_VERSION, 1u) & 0x80u) == 0u && kind4 == 0x18u) names += 8u;
        const uint8_t *name = sor2_data((uint32_t)((int32_t)names + (int16_t)kind4), 8u);
        for (uint32_t i = 0; i < 8u; i++) sor2_w8(self + OBJ_NAME + i, name[i]);
        const uint32_t face = sor2_be32(sor2_data((uint32_t)((int32_t)FACES + (int16_t)kind2), 4u));
        sor2_vdp_ctrl32(face_cmd);
        const uint8_t *tiles = sor2_data(face, 128u);
        for (uint32_t i = 0; i < 64u; i++) sor2_vdp_data(sor2_be16(tiles + 2u * i));
        a6 = face + 0x80u;
        sor2_draw_panel(self, 0x87D087DAu);
        const uint16_t blink = (uint16_t)(sor2_r16(self + OBJ_BLINK) + 1u);
        sor2_w16(self + OBJ_BLINK, blink);
        if ((blink & 0x30u) != 0u) text = SELECT_TEXT;
    }
    sor2_vdp_ctrl32(sor2_r32(self + OBJ_VDP_CMD) + 0x00FE0000u);
    sor2_draw_text(text, VDP_DATA);
    return a6;
}
