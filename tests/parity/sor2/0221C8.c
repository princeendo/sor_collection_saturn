/*
 * $0221C8 sor2_ending_texts2: no inputs; its caller reads no register it
 * leaves. Work RAM is compared.
 *
 * @from 133930
 * @every 1
 * @mutant s/0x02262Eu, 0x02265Eu/0x02262Eu, 0x02265Fu/
 * @mutant s/0x02274Cu, 0x022760u}/0x02274Cu}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_texts2();
    return true;
}

SOR2_PARITY_ENTRY(0x0221C8u, call, "sor2_ending_texts2", 0u)
