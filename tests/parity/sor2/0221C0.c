/*
 * $0221C0 sor2_ending_texts0: no inputs; its caller reads no register it
 * leaves. Work RAM is compared.
 *
 * @from 131650
 * @every 1
 * @mutant s/0x0223E4u, 0x02240Cu/0x0223E4u, 0x02240Du/
 * @mutant s/0x0224A6u, 0xFFFFFFFFu,/0x0224A6u,/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_texts0();
    return true;
}

SOR2_PARITY_ENTRY(0x0221C0u, call, "sor2_ending_texts0", 0u)
