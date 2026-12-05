/*
 * $015E72 sor2_electra_whip: Electra in A2, from her state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/OBJ_TIMER, 0x1Eu/OBJ_TIMER, 0x1Du/
 * @mutant s/OBJ_TIMER, 4u/OBJ_TIMER, 5u/
 * @mutant s/0xFFCD0000u/0xFFCC0000u/
 * @mutant s/0x00010000u);/0x00020000u);/
 * @mutant s/OBJ_ANIM) + 2u/OBJ_ANIM) + 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_electra_whip(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015E72u, call, "sor2_electra_whip", 2u)
