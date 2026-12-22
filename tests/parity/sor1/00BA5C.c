/*
 * $00BA5C sor1_scroll_set: the value and plane D0, the lines D1. No result.
 *
 * @mutant s/? 0xFF5E02u : 0xFF5E00u/? 0xFF5E00u : 0xFF5E02u/
 * @mutant s/value >> 16)/value)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_scroll_set(in->d[0], in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BA5Cu, call, "sor1_scroll_set", 0u)
