/*
 * $010412 sor1_vdp_fill: the value D1; A1 is the data port.
 *
 * @mutant s/sor1_dev_tiles(cells, sizeof cells)/sor1_dev_tiles(cells, 124u)/
 * @sweep FFFF00 0 0 --setreg D1 12345678
 * @mutant s/value >> 24/value >> 16/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_vdp_fill(in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x010412u, call, "sor1_vdp_fill", 0u)
