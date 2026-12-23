/*
 * $00BE2E sor1_story_palette_next: the object A0. No result.
 *
 * @mutant s/index + 0x10u/index + 0x11u/
 * @mutant s/index + 1u/index + 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_palette_next(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BE2Eu, call, "sor1_story_palette_next", 0u)
