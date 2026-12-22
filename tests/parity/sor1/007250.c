/*
 * $007250 sor1_object_idle: the object A0. No result.
 *
 * @mutant s/{ (void)object; }/{ sor1_w8(object + 0x31u, 0xA5u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_idle(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007250u, call, "sor1_object_idle", 0u)
