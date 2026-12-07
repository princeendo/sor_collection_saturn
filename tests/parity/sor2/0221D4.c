/*
 * $0221D4 sor2_ending_texts5: no inputs; its caller reads no register it
 * leaves. Work RAM is compared.
 *
 * @from 136870
 * @every 1
 * @mutant s/0x022962u, 0x02297Eu/0x022962u, 0x02297Fu/
 * @mutant s/0x0229BCu}/0x0229BDu}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_texts5();
    return true;
}

SOR2_PARITY_ENTRY(0x0221D4u, call, "sor2_ending_texts5", 0u)
