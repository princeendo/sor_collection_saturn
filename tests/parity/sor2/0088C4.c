/*
 * $0088C4 sor2_area_fade_in: the caller's D6.W, D7.W and A6 (kept at
 * $FFFC32-$FFFC39). Its caller ($00A508) reads no register it leaves.
 * Every call is captured (26; 3 in Stage 1). Replays stop at the first
 * frame wait, after the level and the kept registers are set.
 *
 * Not checked here: the eight levels past the waits. Past the waits
 * (through-waits) the later stages' captures reach background handlers
 * outside the slice ($003332 and others); on Stage 1's three captures
 * alone, through-waits replays (outside this spec) pass.
 *
 * @every 1
 * @mutant s/sor2_w16(FADE_LEVEL, 7u);/sor2_w16(FADE_LEVEL, 8u);/
 * @mutant s/sor2_w16(FADE_SAVE_D6, d6);/sor2_w16(FADE_SAVE_D6, d7);/
 * @mutant s/sor2_w32(FADE_SAVE_A6, a6);/sor2_w32(FADE_SAVE_A6, a6 + 2u);/
 * @mutant s/sor2_w16(FADE_WAIT, 4u);/sor2_w16(FADE_WAIT, 5u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_fade_in((uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x0088C4u, call, "sor2_area_fade_in", 6u)
