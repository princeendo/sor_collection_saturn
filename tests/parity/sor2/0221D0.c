/*
 * $0221D0 sor2_ending_texts4: no inputs; its caller reads no register it
 * leaves. Work RAM is compared.
 *
 * @from 135730
 * @every 1
 * @mutant s/0x02281Cu, 0x022840u/0x02281Cu, 0x022841u/
 * @mutant s/0x02294Cu}/0x02294Du}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_texts4();
    return true;
}

SOR2_PARITY_ENTRY(0x0221D0u, call, "sor2_ending_texts4", 0u)
