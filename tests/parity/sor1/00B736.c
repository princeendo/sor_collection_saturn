/*
 * $00B736 sor1_story_palette: the index D0; callers read A6.
 *
 * @mutant s/index \* 2u, 2u/index * 4u + 2u, 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_story_palette(in->d[0]) == ref->end.a[6];
}

SOR1_PARITY_ENTRY(0x00B736u, call, "sor1_story_palette", 0u)
