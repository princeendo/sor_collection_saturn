/*
 * $00E610 sor2_player1_in_play: no input. Its callers read C alone, which
 * is compared (C set: not in play).
 *
 * @every 136
 * @sweep FFEF00 0 52 --set8 FFEF00 00 --set8 FFEF01 00 --max 4
 * @sweep FFEF00 65520 65535 --set8 FFEF00 00 --set8 FFEF01 00 --max 4
 * @mutant s/state < STATE_IN_PLAY_END/state <= STATE_IN_PLAY_END/
 * @mutant s/return state != 0u \&\& state/return state/
 * @mutant s/{ return in_play(PLAYER1); }/{ return in_play(PLAYER2); }/
 * @mutant s/STATE_IN_PLAY_END = 0x32u/STATE_IN_PLAY_END = 0x8000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_player1_in_play() == ((ref->end.sr & 1u) == 0u);
}

SOR2_PARITY_ENTRY(0x00E610u, call, "sor2_player1_in_play", 2u)
