/*
 * $0102A2 sor2_duel_p2_wins_round: the duel frame's branch target when
 * player 2 wins the round. Its inputs are the D3.B, D6.W, D7.W and A6 the
 * frame's callees left (sor2_left_t, the captured ones); it returns to
 * the frame's caller, which reads no register it leaves. Replays run
 * through the frame waits and the DMA waits (the letters, 120 frames,
 * the fade and the next round's area set-up) to that return: work RAM,
 * the port writes and the device reads, in order, and the number of
 * waits are compared.
 *
 * No M2.2a route has player 1 knocked out in a duel, so the captures
 * come from the route duel-p2-ko-match (research/m2.2a-routes/): the duel
 * on stage 0, player 1 standing while player 2 punches until player 1 is
 * down with no health shown, twice. @every 1 takes each call: the first
 * round's end (the next round's area set-up) and the second's, the
 * match's end (two wins: the next mode the select screen, $FFFC00 = $18,
 * and the fade out).
 *
 * @dead: the fade ($008812) saves D6.W, D7.W and A6 at $FFFC32-$FFFC39;
 * the D7.W there is what the letters' unpacking and the frame waits left
 * on the 68000, which the lift does not model (sor2_duel_frame.c), and
 * nothing reads those bytes before $001824 or $001884 writes them again
 * (D-121).
 *
 * @route duel-p2-ko-match
 * @from 1990
 * @every 1
 * @through-waits
 * @through-dma
 * @dead $FFFC32 $FFFC39
 * @mutant s/if (winner != 0u) sor2_w16(winner + OBJ_WINS, (uint16_t)(sor2_r16(winner + OBJ_WINS) + 1u));//
 * @mutant s/sor2_r16(winner + OBJ_WINS) + 1u/sor2_r16(winner + OBJ_WINS) + 2u/
 * @mutant s/    round_won(P2, 0x010418u, r);/    round_won(P2, 0x0103CAu, r);/
 * @mutant s/    round_won(P2, 0x010418u, r);/    round_won(P1, 0x010418u, r);/
 * @mutant s/r = sor2_wait_frames_left(0x77u, r);/r = sor2_wait_frames_left(0x76u, r);/
 * @mutant s/WINS_NEEDED = 2u/WINS_NEEDED = 1u/
 * @mutant s/sor2_w16(TIMER, 0x9900u);/sor2_w16(TIMER, 0x9800u);/
 * @mutant s/sor2_w16(SCREEN_MODE, MODE_SELECT);/sor2_w16(SCREEN_MODE, 0x0014u);/
 * @mutant s/sor2_w16(SCREEN_MODE, MODE_SELECT);/(void)0;/
 * @mutant s/|| sor2_r16(P2 + OBJ_WINS) == WINS_NEEDED/|| sor2_r16(P2 + OBJ_WINS) == 3u/
 * @mutant s/^        (void)sor2_screen_fade_out(r.d6, r.d7, r.a6, r.d2);/        (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_duel_p2_wins_round(sor2_left_in(in));
    return true;
}

SOR2_PARITY_ENTRY(0x0102A2u, call, "sor2_duel_p2_wins_round", 0u)
