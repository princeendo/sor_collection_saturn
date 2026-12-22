/*
 * $00B748 sor1_story_unpack: the index D7. No result.
 *
 * @mutant s/index \* 8u/index * 4u/
 * @mutant s/be32(row + 4)/be32(row)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_unpack((uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B748u, call, "sor1_story_unpack", 0u)
