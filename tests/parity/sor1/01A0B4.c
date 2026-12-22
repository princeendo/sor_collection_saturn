/*
 * $01A0B4 sor1_players_cells: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFB851 01 --set8 FFB852 02 --set8 FFB853 03 --set8 FFB8D1 01 --set8 FFB8D2 03 --set8 FFB8D3 04
 * @mutant s/0x70000082u/0x78000082u/
 * @mutant s/0x74000082u/0x7C000082u/
 * @mutant s/0x7C000082u/0x74000082u/
 * @mutant s/0x78000082u/0x70000082u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_players_cells();
    return true;
}

SOR1_PARITY_ENTRY(0x01A0B4u, call, "sor1_players_cells", 0u)
