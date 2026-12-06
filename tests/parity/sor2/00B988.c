/*
 * $00B988 sor2_game_over: the player in A2, jumped to from $00BB9C and
 * $008410, whose callers read no register it leaves; work RAM and the port
 * writes are compared. Sweeps: a score that ranks (the initials entry) and
 * one that does not, with continues 0-2 (out, or the prompt with its
 * digit), $FFFC6D set (NEW GAME), and the ending's stage $10.
 *
 * @every 1
 * @nohold-every 1
 * @sweep 96 0 0 --set8 96 99 --set8 97 99
 * @sweep A4 0 2 --set8 96 00 --set8 97 00 --set8 98 00 --set8 A4 00 --set8 A5 00
 * @sweep A4 0 0 --set8 96 00 --set8 97 00 --set8 98 00 --set8 A4 00 --set8 A5 01 --set8 FFFC6D 01
 * @sweep A4 0 0 --set8 96 00 --set8 97 00 --set8 98 00 --set8 FFFC42 00 --set8 FFFC43 10
 * @mutant s/return s > e ? 1 : -1;/return s < e ? 1 : -1;/
 * @mutant s/sor2_w16(self + OBJ_STATE, STATE_ENTRY);/sor2_w16(self + OBJ_STATE, STATE_CONTINUE);/
 * @mutant s/0x00FA0000u/0x00F80000u/
 * @mutant s/cmd + 0x00800000u, TEXT_STARS/cmd + 0x00820000u, TEXT_STARS/
 * @mutant s/STAGE_ENDING = 0x10u/STAGE_ENDING = 0x12u/
 * @mutant s/STATE_OUT = 0x3Au/STATE_OUT = 0x3Cu/
 * @mutant s/+ 0x30u + sor2_r16(FONT_BASE)/+ 0x31u + sor2_r16(FONT_BASE)/
 * @mutant s/sor2_r8(OTHER_MODE) != 0u ? TEXT_NEW_GAME/sor2_r8(OTHER_MODE) == 0u ? TEXT_NEW_GAME/
 * @mutant s/+ 0x00020000u;/+ 0x00040000u;/
 * @mutant s/cmd + 0x01000000u/cmd + 0x00800000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_game_over(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B988u, call, "sor2_game_over", 2u)
