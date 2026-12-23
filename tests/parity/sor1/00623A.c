/*
 * $00623A sor1_weapon_start_623a: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 BF --set8 FFD930 01 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 10 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 07 --setreg A0 FFFFD900
 * @mutant s/object, 4u, 0x06FB5Au/object, 1u, 0x06FB5Au/
 * @mutant s/0x06FB5Au/0x06FD42u/
 * @mutant s/^    sor1_state_next_0(object, animations, 0u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_start_623a(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00623Au, call, "sor1_weapon_start_623a", 0u)
