/*
 * $00B83E sor2_player_initials: the player in A2, the buttons in D7.W
 * (state $3C), from the player dispatchers, which read no register it
 * leaves; work RAM and the port writes are compared. The route captures it
 * after the ending. Sweeps: right from the last letter and left from the
 * first (the wraps), A on END, A and B at each place, the idle count at its
 * limit, and right with all three letters in.
 *
 * @every 7
 * @nohold-every 22
 * @sweep 72 0 0 --set8 72 00 --set8 73 20 --set8 3A 00 --set8 3B 00 --setreg D7 0008
 * @sweep 72 0 0 --set8 72 00 --set8 73 00 --set8 3A 00 --set8 3B 02 --setreg D7 0004
 * @sweep 72 0 0 --set8 72 00 --set8 73 1F --setreg D7 0020
 * @sweep 3A 0 4 --step 2 --set8 3A 00 --set8 3B 00 --set8 72 00 --set8 73 05 --setreg D7 0020
 * @sweep 3A 0 6 --step 2 --set8 3A 00 --set8 3B 00 --setreg D7 0010
 * @sweep BC 0 0 --set8 BC 07 --set8 BD 07 --setreg D7 0000
 * @sweep 3A 0 0 --set8 3A 00 --set8 3B 06 --setreg D7 0008
 * @mutant s/IDLE_LIMIT = 0x0708u/IDLE_LIMIT = 0x0709u/
 * @mutant s/if ((buttons \& 0xFFu) != 0u) sor2_w16(self + OBJ_IDLE, 0u);/if ((buttons \& 0xF0u) != 0u) sor2_w16(self + OBJ_IDLE, 0u);/
 * @mutant s/if (l == LETTER_LAST + 1u) sor2_w16(self + OBJ_LETTER, 0u);/if (l == LETTER_LAST) sor2_w16(self + OBJ_LETTER, 0u);/
 * @mutant s/if ((int16_t)l < 0) sor2_w16(self + OBJ_LETTER, LETTER_LAST);/if ((int16_t)l < 0) sor2_w16(self + OBJ_LETTER, LETTER_END);/
 * @mutant s/LETTER_END = 0x1Fu/LETTER_END = 0x1Eu/
 * @mutant s/if (sor2_r16(self + OBJ_3A) == 6u) sor2_w16(self + OBJ_LETTER, LETTER_END);/if (sor2_r16(self + OBJ_3A) == 4u) sor2_w16(self + OBJ_LETTER, LETTER_END);/
 * @mutant s/sor2_w8(self + (uint32_t)(int32_t)(int16_t)at, 0x20u);/sor2_w8(self + (uint32_t)(int32_t)(int16_t)at, 0x21u);/
 * @mutant s/(self == PLAYER1 ? 0x18u : 0x42u)/(self == PLAYER1 ? 0x1Au : 0x44u)/
 * @mutant s/letter == END_CHAR ? 0x20u : letter/letter/
 * @mutant s/sor2_vdp_data((uint16_t)(0x20u + sor2_r16(FONT_BASE)));/sor2_vdp_data((uint16_t)(0x21u + sor2_r16(FONT_BASE)));/
 * @mutant s/(sor2_r16(self + OBJ_3A) - 2u)/(sor2_r16(self + OBJ_3A) - 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_initials(in->a[2], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B83Eu, call, "sor2_player_initials", 2u)
