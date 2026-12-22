/*
 * $0069CA sor1_state_none_69ca: the object A0. No result.
 *
 * @mutant s/{ (void)object; }/{ sor1_w8(object, sor1_r8(object) ^ 1u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_none_69ca(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0069CAu, call, "sor1_state_none_69ca", 0u)
