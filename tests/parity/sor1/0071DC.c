/*
 * $0071DC sor1_object_71dc: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA05 40 --set8 FFF50E 00 --set8 FFF50F 01 --set8 FFD90A 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA05 40 --set8 FFF50E 01 --set8 FFF50F 00 --set8 FFD90A 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA05 40 --set8 FFF50E 00 --set8 FFF50F 00 --set8 FFD90A 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA05 BF --set8 FFF50E 00 --set8 FFF50F 01 --set8 FFD90A 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @mutant / sor1_object_71dc(/,/^}/s/case 0u: lit_start(object); break;/case 0u: lit_step(object); break;/
 * @mutant / sor1_object_71dc(/,/^}/s/case 1u: lit_step(object); break;/case 1u: lit_start(object); break;/
 * @mutant s/^    bits_set(object, 0x80u);$/    ;/
 * @mutant s/0x18u, 0x60u);/0x18u, 0x61u);/
 * @mutant s/0x06D672u/0x06D5EEu/
 * @mutant s/(0xFFFA05u) \& 0x40u/(0xFFFA05u) \& 0x80u/
 * @mutant s/ \&\& sor1_r16(0xFFF50Eu) != 0u//
 * @mutant s/0x0Au, 1u);$/0x0Au, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_71dc(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0071DCu, call, "sor1_object_71dc", 0u)
