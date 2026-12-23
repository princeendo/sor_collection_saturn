/*
 * $0067A4 sor1_go_sign: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFE002 12 --set8 FFE003 34 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE002 12 --set8 FFE003 34 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD950 99 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD90D 01 --set8 FFD950 04 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD90D 01 --set8 FFD950 00 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD90D 01 --set8 FFD950 00 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD90D 02 --set8 FFD950 04 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD90D 01 --set8 FFD950 04 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD90D 01 --set8 FFD950 00 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD90D 01 --set8 FFD950 00 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD90D 02 --set8 FFD950 04 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD90D 01 --set8 FFD950 04 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD90D 01 --set8 FFD950 00 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD90D 01 --set8 FFD950 00 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD90D 02 --set8 FFD950 04 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD90D 01 --set8 FFD950 01 --set8 FFD952 01 --set8 FFD953 00 --set8 FFE002 01 --set8 FFE003 01 --setreg A0 FFFFD900
 * @mutant / sor1_go_sign(/,/^}/s/case 0u: sign_start(object); break;/case 0u: sign_blink_start(object); break;/
 * @mutant / sor1_go_sign(/,/^}/s/case 1u: sign_blink_start(object); break;/case 1u: sign_off(object); break;/
 * @mutant / sor1_go_sign(/,/^}/s/case 2u: sign_off(object); break;/case 2u: sign_on(object); break;/
 * @mutant / sor1_go_sign(/,/^}/s/case 3u: sign_on(object); break;/case 3u: sign_again(object); break;/
 * @mutant / sor1_go_sign(/,/^}/s/case 4u: sign_again(object); break;/case 4u: sign_on(object); break;/
 * @mutant s/== 7u;/== 6u;/
 * @mutant s/stage_8 ? 0x28u : 0xF0u/stage_8 ? 0x29u : 0xF0u/
 * @mutant s/stage_8 ? 0x28u : 0xF0u/stage_8 ? 0x28u : 0xF1u/
 * @mutant s/0x14u, 0x71u/0x14u, 0x70u/
 * @mutant s/0x06F06Eu, stage_8 ? 2u : 0u/0x06F06Eu, stage_8 ? 0u : 2u/
 * @mutant s/0x50u, 4u);$/0x50u, 5u);/
 * @mutant s/^    bits_set(object, 1u);$/    ;/
 * @mutant s/0x0Du, 6u/0x0Du, 7u/
 * @mutant s/STATE) - 2u/STATE) - 1u/
 * @mutant s/!= sor1_r16(0xFFE002u)) {/== sor1_r16(0xFFE002u)) {/
 * @mutant s/0x0Du, 0x30u/0x0Du, 0x31u/
 * @mutant s/STATE) - 3u/STATE) - 2u/
 * @mutant s/^    sor1_w16(object + 0x52u, sor1_r16(0xFFE002u));/    ;/
 * @mutant s/^    bits_set(object, 2u);$/    ;/
 * @mutant s/(left \& 0x80u) == 0u) {/(left \& 0x7Fu) != 0u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_go_sign(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0067A4u, call, "sor1_go_sign", 0u)
