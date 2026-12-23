/*
 * $001802 sor1_select_send: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB951 01 --set8 FFB952 01 --set8 FFB953 01 --set8 FFB9D1 01 --set8 FFB9D2 02 --set8 FFB9D3 03 --set8 FFBA51 01 --set8 FFBA52 03 --set8 FFBA53 04
 * @sweep FFFF00 0 0 --set8 FFF906 00
 * @sweep FFFF00 0 0 --set8 FFF906 06
 * @mutant s/if (map != 0u) sor1/if (map > 6u) sor1/
 * @mutant s/0xFFF906u/0xFFF907u/
 * @mutant s/0xFFB900u, 0x70000082u, 0x74000082u/0xFFB900u, 0x74000082u, 0x70000082u/
 * @mutant s/0xFFB980u, 0x78000082u, 0x7C000082u/0xFFB980u, 0x7C000082u, 0x78000082u/
 * @mutant s/0xFFBA00u, 0x50000083u, 0x54000083u/0xFFBA00u, 0x54000083u, 0x50000083u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    (void)ref;
    sor1_select_send();
    return true;
}

SOR1_PARITY_ENTRY(0x001802u, call, "sor1_select_send", 0u)
