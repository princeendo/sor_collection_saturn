/*
 * $01983E sor2_kind20_let_go: kind $20 in A2, from $0198A8, which reads
 * no register it leaves; work RAM is compared.
 *
 * @every 1
 * @from 81400
 * @sweep FFFC22 0 0 --set8 49 FF --set8 CE 12 --set8 D1 34 --max 32
 * @mutant s/~0x30u/~0x10u/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);//
 * @mutant s/OBJ_STATE, 2u/OBJ_STATE, 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_let_go(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01983Eu, call, "sor2_kind20_let_go", 2u)
