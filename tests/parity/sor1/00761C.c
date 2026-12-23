/*
 * $00761C sor1_object_start_761c: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD940 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD940 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD940 80 --set8 FFD901 00 --setreg A0 FFFFD900
 * @mutant s/0x80u);$/0x88u);/
 * @mutant s/bits_set(object, 0xC0u)/bits_set(object, 0x40u)/
 * @mutant s/next_2(object, 0x06EDC2u/next_0(object, 0x06EDC2u/
 * @mutant s/next_shown(object, 0x06EDC2u/next_shown(object, 0x06D5D2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_start_761c(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00761Cu, call, "sor1_object_start_761c", 0u)
