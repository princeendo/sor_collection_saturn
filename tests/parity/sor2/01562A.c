/*
 * $01562A sor2_barbon_dash: Barbon in A2 and the pass's D3.B,
 * from his state table (the pass reads nothing it leaves); work RAM is
 * compared.
 * D3 passes through to $004FB2 untested: no capture or sweep (D3 = 5,
 * Barbon far away) shows a difference with it zeroed.
 *
 * @every 1
 * @sweep 0E 0 1 --set8 16 0 --set8 17 1 --set8 18 0 --set8 19 3 --or8 1E 1
 * @sweep 0E 0 1 --set8 16 0 --set8 17 1 --set8 18 0 --set8 19 2 --or8 1E 1
 * @sweep 1E 0 0 --or8 1E 1
 * @sweep FFFC22 0 0 --setreg D3 5 --set8 1E 0
 * @sweep 20 300 300 --setreg D3 5 --set8 1E 0 --set8 18 0 --set8 19 0
 * @mutant s/0x00200000u/0x00100000u/
 * @mutant s/0x18u) == 3u/0x18u) == 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_dash(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01562Au, call, "sor2_barbon_dash", 2u)
