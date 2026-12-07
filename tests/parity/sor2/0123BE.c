/*
 * $0123BE sor2_kind36_stand: the enemy in A2. Its caller reads no register or flag it
 * leaves; work RAM is compared.
 *
 * @every 1
 * @from 75800
 * @sweep FFFC22 0 0 --or8 49 30
 * @mutant s/\& ~0x10u));/\& ~0x01u));/
 * @mutant s/sor2_w8(self + OBJ_C4, 0u);//
 * @mutant s/0x0002u);/0x0004u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind36_stand(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0123BEu, call, "sor2_kind36_stand", 2u)
