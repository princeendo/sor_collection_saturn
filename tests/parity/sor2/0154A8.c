/*
 * $0154A8 sor2_barbon_break_out: Barbon in A2, from his state table (the
 * pass reads nothing it leaves); work RAM is compared. The sweep puts
 * him on tick 1, frame 5 in each capture, so the bar breaks there.
 *
 * @every 1
 * @sweep 18 5 5 --set8 16 0 --set8 17 1
 * @mutant s/sor2_r16(bar + 0x24u) + 1u/sor2_r16(bar + 0x24u) + 2u/
 * @mutant s/0x000155F2u, 7u/0x000155FAu, 7u/
 * @mutant s/row + 4) << 12/row + 4) << 11/
 * @mutant s/sor2_w8(piece + 0x1Fu, 0xFFu)/sor2_w8(piece + 0x1Fu, 0xFEu)/
 * @mutant s/clear_bit8(self + 0xDEu, 1u);/clear_bit8(self + 0xDEu, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_break_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0154A8u, call, "sor2_barbon_break_out", 2u)
