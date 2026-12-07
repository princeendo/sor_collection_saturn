/*
 * $022FE4 sor2_story_fade_in_start: D1.W, D6.W, D7.W and A6 as its caller
 * ($02345A) sets them; it changes no register, and work RAM is compared.
 *
 * @route continue-gameover
 * @from 23190
 * @every 1
 * @mutant s/FADE_DARKEST = 7u/FADE_DARKEST = 8u/
 * @mutant s/sor2_w16(FADE_TIMER, period);//
 * @mutant s/sor2_w32(FADE_SRC, src);/sor2_w32(FADE_SRC, src + 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_fade_in_start((uint16_t)in->d[1], (uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x022FE4u, call, "sor2_story_fade_in_start", 2u)
