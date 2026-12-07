/*
 * $01D1D0 sor2_twin_remove: the object in A2, the caller's A0. $01D1F8
 * hands on A0 (compared); work RAM is compared.
 *
 * @every 1
 * @from 16000
 * @mutant s/(linked \& 0x01u) != 0u/(linked \& 0x02u) != 0u/
 * @mutant s/sor2_w8(a0 + OBJ_FLAGS, 0u);//
 * @mutant s/sor2_w8(self + OBJ_HIT, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_twin_remove(in->a[2], in->a[0]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x01D1D0u, call, "sor2_twin_remove", 2u)
