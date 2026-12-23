/*
 * $00B36A sor1_object_none: the object A0. No result. No route has such an object: captured at a sibling.
 *
 * @capture-at $0072E2
 * @mutant s/{ (void)object; }/{ sor1_w8(object + 0x31u, 0xA5u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_none(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B36Au, call, "sor1_object_none", 0u)
