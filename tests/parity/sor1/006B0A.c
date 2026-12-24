/*
 * $006B0A sor1_crate_start: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD931 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD931 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD931 06 --setreg A0 FFFFD900
 * @mutant s/^    solid_set(object);/    ;/
 * @mutant s/0x18u, 0xA0u);$/0x18u, 0xA8u);/
 * @mutant s/0x06CCE8u/0x06D2E6u/
 * @mutant s/piece == 0u/piece == 1u/
 * @mutant s/object + 9u, offset/object + 9u, 1u/
 * @mutant s/STATE, 2u);$/STATE, 3u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_crate_start(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006B0Au, call, "sor1_crate_start", 0u)
