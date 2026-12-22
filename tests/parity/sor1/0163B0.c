/*
 * $0163B0 sor1_state_clear: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 02 --set8 FFD967 11 --set8 FFD96D 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 03 --set8 FFD967 11 --set8 FFD96D 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 08 --set8 FFD967 11 --set8 FFD96D 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 09 --set8 FFD967 11 --set8 FFD96D 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 0A --set8 FFD967 11 --set8 FFD96D 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 83 --set8 FFD967 11 --set8 FFD96D 22 --setreg A0 FFD900
 * @mutant s/state < 3u/state < 4u/
 * @mutant s/state < 3u/state < 2u/
 * @mutant s/state != 9u/state != 8u/
 * @mutant s/object + 1u) | 4u/object + 1u) | 0u/
 * @mutant s/0x6Du, 0u);/0x6Du, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_clear(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0163B0u, call, "sor1_state_clear", 0u)
