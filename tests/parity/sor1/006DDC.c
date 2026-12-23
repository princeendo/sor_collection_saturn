/*
 * $006DDC sor1_object_6ddc: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD949 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD949 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD949 02 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD949 03 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 00 --set8 FFFA54 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 00 --set8 FFFA54 00 --set8 FFD901 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 00 --set8 FFFA54 00 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 00 --set8 FFFA54 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 00 --set8 FFFA54 01 --set8 FFD901 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 00 --set8 FFFA54 01 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 01 --set8 FFFA54 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 01 --set8 FFFA54 00 --set8 FFD901 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 01 --set8 FFFA54 00 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 01 --set8 FFFA54 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 01 --set8 FFFA54 01 --set8 FFD901 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD940 01 --set8 FFFA54 01 --set8 FFD901 FF --setreg A0 FFFFD900
 * @mutant / sor1_object_6ddc(/,/^}/s/case 0u: lamp_start(object); break;/case 0u: lamp_step(object); break;/
 * @mutant / sor1_object_6ddc(/,/^}/s/case 1u: lamp_step(object); break;/case 1u: lamp_start(object); break;/
 * @mutant s/^    bits_set(object, 0x80u);$/    ;/
 * @mutant s/0x006E06u/0x006E08u/
 * @mutant s/(object + 0x49u) \* 2u/(object + 0x49u) * 0u/
 * @mutant s/shown(object, 0x06D2E6u)/shown(object, 0x06D2A6u)/
 * @mutant s/^    if (sor1_r8(object + 0x40u) == 0u) return;$/    ;/
 * @mutant s/if (sor1_r8(0xFFFA54u) == 0u) bits_clear/if (sor1_r8(0xFFFA54u) != 0u) bits_clear/
 * @mutant s/bits_clear(object, 4u);/bits_clear(object, 5u);/
 * @mutant s/else bits_set(object, 4u);/else bits_set(object, 6u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_6ddc(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006DDCu, call, "sor1_object_6ddc", 0u)
