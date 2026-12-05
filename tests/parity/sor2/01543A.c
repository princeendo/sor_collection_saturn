/*
 * $01543A sor2_barbon_idle: Barbon in A2, from his state table; it
 * does nothing, so work RAM must stay as it was. The one mutant writes
 * a byte, to show the replays compare.
 *
 * @every 2
 * @mutant s/{ (void)self; }/{ sor2_w8(self + 0x30u, (uint8_t)(sor2_r8(self + 0x30u) + 1u)); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_idle(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01543Au, call, "sor2_barbon_idle", 2u)
