/*
 * $007238 sor1_object_start_7238: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD940 00 --set8 FFD930 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD940 03 --set8 FFD930 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD940 01 --set8 FFD930 02 --setreg A0 FFFFD900
 * @mutant s/0x06D5D2u/0x06D2E6u/
 * @mutant s/object + 0x40u)));/object + 0x41u)));/
 * @mutant s/0x18u, 0xA0u);$/0x18u, 0xA8u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_start_7238(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007238u, call, "sor1_object_start_7238", 0u)
