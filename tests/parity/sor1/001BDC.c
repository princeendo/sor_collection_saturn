/*
 * $001BDC sor1_select_change: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 30 02 --set8 5C 01 --set8 50 00 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 30 05 --set8 5C 01 --set8 50 01 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 30 06 --set8 5C 01 --set8 50 02 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 30 02 --set8 5C 00 --set8 50 00 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 30 05 --set8 5C 00 --set8 50 00 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 30 06 --set8 5C 00 --set8 50 00 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 30 07 --set8 5C 00 --set8 50 01 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 30 09 --set8 5C 00 --set8 50 02 --set8 51 00 --set8 24 12 --set8 25 34 --set8 26 56 --set8 27 78 --set8 18 00 --set8 19 11 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @mutant s/0x5Cu) != 0u/0x5Cu) == 0u/
 * @mutant s/>= 6u)) return/>= 5u)) return/
 * @mutant s/>= 6u)) return/>= 7u)) return/
 * @mutant s/0x24u, 0u/0x24u, 1u/
 * @mutant s/0x00C0u/0x00C1u/
 * @mutant s/on ? 6u : 2u/on ? 7u : 2u/
 * @mutant s/on ? 6u : 2u/on ? 6u : 3u/
 * @mutant s/on ? 0x18u : 0u/on ? 0u : 0x18u/
 * @mutant s/== 1u ? 0u : 2u/== 0u ? 0u : 2u/
 * @mutant s/0xA6u/0xA7u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_select_change(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x001BDCu, call, "sor1_select_change", 0u)
