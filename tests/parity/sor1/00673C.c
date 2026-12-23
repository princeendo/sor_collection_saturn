/*
 * $00673C sor1_object_673c: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @mutant / sor1_object_673c(/,/^}/s/case 0u: still_6748(object); break;/case 0u: break;/
 * @mutant s/0x5Eu/0x5Cu/
 * @mutant s/0x78u, 0x70u/0x78u, 0x71u/
 * @mutant s/0x70u, 0x30u/0x70u, 0x31u/
 * @mutant s/0x00676Eu/0x006770u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_673c(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00673Cu, call, "sor1_object_673c", 0u)
