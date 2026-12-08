/*
 * $00845C sor2_area_walk_off: the caller's D3.B. Its caller reads no
 * register it leaves. Every call is captured (9; Stage 1's at frame
 * 13187). Replays stop at the first frame wait (the loop's first
 * $001A18), after the health top-up ($0084C0).
 *
 * Not checked here: the 181 frames and the ending. Past the waits
 * (@through-waits) the later stages' captures reach background handlers
 * outside the slice ($003332 and others) and the capture spec has no way
 * to keep them out; on Stage 1's capture alone, a through-waits replay
 * (outside this spec) passes, with $FFFC32-$FFFC39 as the source says.
 * The sweep empties player 1's health, so it uses a life ($0083E8).
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00
 * @mutant s/    (void)sor2_end_health();//
 * @mutant s/    (void)sor2_end_health();/    (void)sor2_end_life(PLAYER2);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor2_area_walk_off((uint8_t)in->d[3], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00845Cu, call, "sor2_area_walk_off", 2u)
