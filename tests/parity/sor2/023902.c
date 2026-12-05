/*
 * $023902 sor2_story_fade: the palette offset in A0's low byte and the
 * level D3.W. Its callers ($0238AA, $0238FC) return at once and read no
 * register; work RAM is compared.
 *
 * @every 2
 * @sweep FFFC22 0 0 --setreg D3 0
 * @sweep FFFC22 0 0 --setreg D3 5 --setreg A0 FFFFEC80
 * @mutant s/(uint16_t)(FADE_TOP - level)/(uint16_t)(6u - level)/
 * @mutant s/(uint16_t)(pal \& 0xFFu)/(uint16_t)(pal \& 0x7Fu)/
 * @mutant s/sor2_r16(STORY_COUNT));/(uint16_t)(sor2_r16(STORY_COUNT) - 1u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_fade(in->a[0], (uint16_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x023902u, call, "sor2_story_fade", 0u)
