/*
 * $001DAE sor2_enemy_bars: D3.B, D6.W, D7.W and A6 pass through, or hold
 * what a bar put up ($001E2E: A6 the kind record, D3.B $DA) or taken down
 * ($001E24: D7.W $FFFF) leaves; the stage frame $00762C passes them on to
 * $008188. They are compared with work RAM and the port writes (from
 * $001DCC and $001CE8).
 *
 * @every 225
 * @mutant s/0x51B20003u/0x51B00003u/
 * @mutant s/0x87F8u/0x87F0u/
 * @mutant s/    enemy_bar(PLAYER1, /    enemy_bar(PLAYER2, /
 * @mutant s/    left->d2 = (left->d2 \& 0xFFFF0000u) | TILE_NONE;/    (void)0;/
 * @mutant s/    in.d2 = (in.d2 \& 0xFFFF0000u) | 0x87FCu;/    (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_enemy_bars(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x001DAEu, call, "sor2_enemy_bars", 3u)
