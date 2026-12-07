/*
 * $0221CC sor2_ending_texts3: no inputs; its caller reads no register it
 * leaves. Work RAM is compared.
 *
 * @from 135070
 * @every 1
 * @mutant s/0x02277Eu, 0x0227A2u/0x02277Eu, 0x0227A3u/
 * @mutant s/0x022806u}/0x022807u}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_texts3();
    return true;
}

SOR2_PARITY_ENTRY(0x0221CCu, call, "sor2_ending_texts3", 0u)
