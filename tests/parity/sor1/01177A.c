/*
 * $01177A sor1_score_cells: no argument: the original sets A0 to $FFB880. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF11 12 --set8 FFFF12 98 --set8 FFFF13 07
 * @sweep FFFF00 0 0 --set8 FFFF11 90 --set8 FFFF12 34 --set8 FFFF13 56
 * @mutant s/: 0xFFFF11u;/: 0xFFFF10u;/
 * @mutant s/8u : 0x3Cu/8u : 0x3Au/
 * @mutant s/digits >> 4/digits >> 3/
 * @mutant s/digits \& 15u/digits \& 7u/
 * @mutant s/0x07DBu + (digits >> 4)/0x07DAu + (digits >> 4)/
 * @mutant s/i < 3u; i++, to/i < 2u; i++, to/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_score_cells(0xFFFFB880u);
    return true;
}

SOR1_PARITY_ENTRY(0x01177Au, call, "sor1_score_cells", 0u)
