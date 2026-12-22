/*
 * $00B9BA sor1_story_map: the map D7, the cell base D6, the row step D4. No result.
 *
 * @mutant s/(cells) + add/(cells)/
 * @mutant s/y++, command += row)/y++, command += 0x400000u)/
 * @mutant s/map\[6\] + 1u/map[6]/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_map(in->d[7], (uint16_t)in->d[6], in->d[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B9BAu, call, "sor1_story_map", 0u)
