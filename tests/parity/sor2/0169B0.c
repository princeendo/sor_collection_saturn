/*
 * $0169B0 sor2_signal_air: Signal in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 5E 0 --set8 2E FF
 * @mutant s/rise + 0x4000u/rise + 0x3000u/
 * @mutant s/if ((next & 0x80000000u) != 0u) return;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_air(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0169B0u, call, "sor2_signal_air", 2u)
