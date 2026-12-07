/*
 * $0221C4 sor2_ending_texts1: no inputs; its caller reads no register it
 * leaves. Work RAM is compared.
 *
 * @from 132790
 * @every 1
 * @mutant s/0x0224F8u, 0x022520u/0x0224F8u, 0x022521u/
 * @mutant s/0x022616u}/0x022616u, 0u}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_texts1();
    return true;
}

SOR2_PARITY_ENTRY(0x0221C4u, call, "sor2_ending_texts1", 0u)
