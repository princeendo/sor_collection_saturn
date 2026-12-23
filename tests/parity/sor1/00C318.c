/*
 * $00C318 sor1_story_map_light: the object A0. The made one in A1.
 *
 * @sweep FFFF00 0 0 --set8 FFD958 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 02 --setreg A0 FFFFD900
 * @mutant s/82(0u);/82(1u);/
 * @mutant s/^    sor1_story_map_next(object);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (uint16_t)sor1_story_map_light(in->a[0]) == (uint16_t)ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x00C318u, call, "sor1_story_map_light", 0u)
