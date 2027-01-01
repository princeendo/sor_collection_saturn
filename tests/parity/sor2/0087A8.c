/*
 * $0087A8 sor2_walk_in_frame: the caller's D3.B. Its callers read no
 * register it leaves; work RAM and the port writes (the bars, and the
 * columns and rows $003162 draws) are compared. Every call is captured
 * (most are $008790's, which falls into it): Stage 1's and stage 2's
 * (whose background handlers $003276 and $0032D6 are lifted). The sweeps
 * take the duel ($FFFC18 = 2), stage 2 area 8 and stage 6 area $12,
 * where the background is left alone.
 *
 * @every 1
 * @sweep FFFC18 0 0 --set8 FFFC19 02
 * @sweep FFFC22 0 0 --set8 FFFC43 02 --set8 FFFC45 08
 * @sweep FFFC22 0 0 --set8 FFFC43 06 --set8 FFFC45 12
 * @mutant s/if (sor2_r16(GAME_MODE) == 2u) return /if (sor2_r16(GAME_MODE) == 3u) return /
 * @mutant s/stage == 2u \&\& area == 8u/stage == 2u \&\& area == 10u/
 * @mutant s/stage == 6u \&\& area == 0x12u/stage == 6u \&\& area == 0x14u/
 * @mutant s/sor2_player_tick_free_d6(PLAYER2, PLAYER1, sor2_r16(BUTTONS2), d3, d6, &d7)/sor2_player_tick_free_d6(PLAYER2, PLAYER1, sor2_r16(BUTTONS1), d3, d6, \&d7)/
 * @mutant s/    d3 = sor2_life_step(PLAYER2, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_walk_in_frame((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0087A8u, call, "sor2_walk_in_frame", 2u)
