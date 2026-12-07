/*
 * $01CB72 sor2_kind20_release: enemy kind $14 in A2, from its state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @from 16000
 * @sweep FFFC22 0 0 --or8 1E 30 --or8 49 C0 --max 64
 * @mutant s/\& ~0x10u/\& ~0x20u/
 * @mutant s/\& ~0x80u/\& ~0x40u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_release(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CB72u, call, "sor2_kind20_release", 2u)
