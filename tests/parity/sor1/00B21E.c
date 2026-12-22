/*
 * $00B21E sor1_move_height: the object A0. No result.
 *
 * @mutant s/r32(object + 0x24u)); }/r32(object + 0x20u)); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_move_height(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B21Eu, call, "sor1_move_height", 0u)
