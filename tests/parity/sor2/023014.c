/*
 * $023014 sor2_story_fade_out_start: D1.W, D6.W, D7.W and A6 as its only
 * caller (the intro's step 5, $022FB2) sets them; it changes no register,
 * and work RAM is compared. The route attract-idle (power on, no input)
 * lets the story intro run out and calls it once, at tick 3964.
 *
 * @route attract-idle
 * @from 3900
 * @every 1
 * @mutant s/FADE_OUT = 2u/FADE_OUT = 1u/
 * @mutant s/FADE_BRIGHTEST = 0u/FADE_BRIGHTEST = 7u/
 * @mutant s/sor2_w16(FADE_TIMER, period);//
 * @mutant s/sor2_w32(FADE_SRC, src);/sor2_w32(FADE_SRC, src + 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_fade_out_start((uint16_t)in->d[1], (uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x023014u, call, "sor2_story_fade_out_start", 2u)
