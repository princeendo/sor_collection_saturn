/*
 * $005BE2 sor1_object_clear_5be2: the object A0. No result.
 *
 * @mutant s/sor1_fill128(object, 0u); }/sor1_fill128(object, 1u); }/
 * @mutant s/{ (void)sor1_fill128(object, 0u); }/{ (void)object; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_clear_5be2(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x005BE2u, call, "sor1_object_clear_5be2", 0u)
