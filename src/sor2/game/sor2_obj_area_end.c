/*
 * The end of an area (M2.2b): handlers the area dispatcher $0081FA calls
 * by stage and area, and the players' marks at the area's end.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_LIVES = 0x82u, /* word: below 0, out of the game */
    STAGE = 0xFFFFFC42u,
    AREA = 0xFFFFFC44u,
};

/*
 * @routine $00839C
 *
 * An area end with nothing to do (an RTS in the dispatcher $0081FA's
 * tables). Its caller reads no register.
 */
void sor2_area_end_none(void) {}

/*
 * @routine $008496
 *
 * Mark the player `self` (A2) at the area's end in the word `mark` (A0;
 * $FFFC6E for player 1, $FFFC70 for player 2): the word cleared, then,
 * when its lives +$82 are not below 0, bit 3 of the word's high byte
 * set, and bit 1 too in stage 6 area $14 ($FFFC42, $FFFC44). Returns
 * true when the lives were not below 0: the original then sets D7.B to
 * $FF and otherwise leaves it, and its callers ($00A52E, $00A544 in
 * $00A482, which clear D7.B first; $008478, $008484) read D7.B alone.
 */
bool sor2_mark_player(uint32_t self, uint32_t mark) {
    sor2_w16(mark, 0u);
    if ((int16_t)sor2_r16(self + OBJ_LIVES) < 0) return false;
    sor2_w8(mark, (uint8_t)(sor2_r8(mark) | 0x08u));
    if (sor2_r16(STAGE) == 6u && sor2_r16(AREA) == 0x14u) sor2_w8(mark, (uint8_t)(sor2_r8(mark) | 0x02u));
    return true;
}
