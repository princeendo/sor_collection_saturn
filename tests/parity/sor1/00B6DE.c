/*
 * $00B6DE sor1_script_step: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 01 --set8 FFFA30 00 --set8 FFFA31 05 --set8 FFFA32 00 --set8 FFFA33 00
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFA30 00 --set8 FFFA31 05 --set8 FFFA32 00 --set8 FFFA33 00
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFA30 04 --set8 FFFA31 05 --set8 FFFA32 00 --set8 FFFA33 00
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFA30 04 --set8 FFFA31 04 --set8 FFFA32 00 --set8 FFFA33 13
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFA30 05 --set8 FFFA31 04 --set8 FFFA32 01 --set8 FFFA33 13
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFA30 00 --set8 FFFA31 FF --set8 FFFA32 00 --set8 FFFA33 13
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFA30 00 --set8 FFFA31 00 --set8 FFFA32 00 --set8 FFFA33 13
 * @mutant s/0xFFFB06u) != 0u/0xFFFB06u) > 1u/
 * @mutant s/(int8_t)sor1_r8(0xFFFA31u)/sor1_r8(0xFFFA31u)/
 * @mutant s/< (int8_t)next/<= (int8_t)next/
 * @mutant s/at \* 8u/next * 8u/
 * @mutant s/0xFFFA33u/0xFFFA32u/
 * @mutant s/record\[3\]/record[2]/
 * @mutant s/record + 4)/record + 6)/
 * @mutant s/record + 6)/record + 4)/
 * @mutant s/object + 0x66u/object + 0x68u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_script_step();
    return true;
}

SOR1_PARITY_ENTRY(0x00B6DEu, call, "sor1_script_step", 0u)
