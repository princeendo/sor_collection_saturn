/*
 * $00B82C sor1_story_fade: the object A0, the colours A6. No result.
 *
 * @sweep FFFF00 0 0 --set8 68 05 --set8 69 02
 * @mutant s/0x68u));/0x69u));/
 * @mutant s/    sor1_palette_full(colours);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_fade(in->a[0], in->a[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B82Cu, call, "sor1_story_fade", 0u)
