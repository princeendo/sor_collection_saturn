/*
 * $01DC24 sor2_kind44_add_shot: the previous link in A1, the enemy in A2. Its callers read
 * A1 (compared); work RAM is compared.
 *
 * @every 1
 * @from 110500
 * @sweep 0E 0 1
 * @mutant s/0x002Cu);/0x002Du);/
 * @mutant s/- 0x0014u/- 0x0012u/
 * @mutant s/0xFFBCu/0xFFBEu/
 * @mutant s/>> 5));/>> 4));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind44_add_shot(in->a[1], in->a[2]) == ref->end.a[1];
}

SOR2_PARITY_ENTRY(0x01DC24u, call, "sor2_kind44_add_shot", 2u)
