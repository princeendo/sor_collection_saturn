/*
 * $006A0C sor2_select_turn: the record in A2, the other's in A3, the
 * pressed buttons in D7.B. Its callers reload every register they read;
 * work RAM, the port writes and the sound requests are compared. The
 * route presses only start on the screen, so sweeps press right, left
 * and B, in each game mode ($FC18 0-2), with and without a choice made.
 *
 * @from 1405
 * @every 1
 * @sweep FFFC18 -1 1 --setreg D7 08
 * @sweep FFFC18 -1 1 --setreg D7 04
 * @sweep FFFC18 -1 1 --setreg D7 10
 * @sweep FFFC18 -1 1 --setreg D7 10 --set8 3A FF
 * @sweep FFFC18 -1 1 --setreg D7 10 --set8 FFF03A FF
 * @sweep FFFC18 -1 1 --setreg D7 08 --set8 3A FF
 * @sweep FFFC18 -1 1 --setreg D7 80
 * @sweep FFFC18 -1 1 --setreg D7 20
 * @sweep 0C 0 6 --step 2 --setreg D7 08
 * @sweep 0C 0 6 --step 2 --setreg D7 04
 * @sweep 0C 0 6 --step 2 --setreg D7 0C --set8 FFFD11 01
 * @mutant s/TEXT_BLANK1);/TEXT_EXIT1);/
 * @mutant s/if ((pressed \& BUTTON_B) != 0u) sor2_w8/if ((pressed \& BUTTON_LEFT) != 0u) sor2_w8/
 * @mutant s/sor2_w16(SCREEN_MODE, SCREEN_MODE_TITLE);/sor2_w16(SCREEN_MODE, 0x000Bu);/
 * @mutant s/== 2u \&\& none_chosen())/== 1u \&\& none_chosen())/
 * @mutant s/| sor2_r8(P2_CHOSEN)/| 0u/
 * @mutant s/== 8u) sor2_w16/== 6u) sor2_w16/
 * @mutant s/? 6u : kind/? 4u : kind/
 * @mutant s/sor2_r8(SAME_KIND_OK) == 0u \&\& //
 * @mutant s/sor2_r16(GAME_MODE) != 2u \&\&//
 * @mutant s/return sor2_r16(GAME_MODE) != 0u \&\& /return /
 * @mutant s/BUTTONS_CHOOSE = 0xA0u/BUTTONS_CHOOSE = 0x80u/
 * @mutant s/sor2_sound_request(SOUND_CHOOSE)/sor2_sound_request(SOUND_MOVE)/
 * @mutant s/^            sor2_w16(self + REC_REDRAW, 0xFFFFu);$//
 * @mutant s/(pressed \& BUTTON_RIGHT)/(pressed \& 0x01u)/
 * @mutant s/(pressed \& BUTTON_LEFT) != 0u) {/(pressed \& 0x02u) != 0u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_select_turn(in->a[2], in->a[3], (uint8_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x006A0Cu, call, "sor2_select_turn", 2u)
