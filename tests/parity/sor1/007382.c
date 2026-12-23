/*
 * $007382 sor1_box_start_7382: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD931 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD931 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD931 06 --setreg A0 FFFFD900
 * @mutant s/0x06DB60u/0x06D2E6u/
 * @mutant s/0x18u, 0xA0u);$/0x18u, 0xA8u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_box_start_7382(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007382u, call, "sor1_box_start_7382", 0u)
