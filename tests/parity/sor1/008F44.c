/*
 * $008F44 sor1_first_screen_mode: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB02 00 --set8 FFFB03 00 --set8 FFFC05 00 --set8 FFFC06 00 --set8 FFFC09 00 --set8 FFFB06 12 --set8 FFFB07 34
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB02 00 --set8 FFFB03 00 --set8 FFFC05 80 --set8 FFFC06 00 --set8 FFFC09 00 --set8 FFFB06 12 --set8 FFFB07 34
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB02 00 --set8 FFFB03 10 --set8 FFFC05 00 --set8 FFFC06 00 --set8 FFFC09 00 --set8 FFFB06 12 --set8 FFFB07 34
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB02 00 --set8 FFFB03 10 --set8 FFFC05 80 --set8 FFFC06 00 --set8 FFFC09 00 --set8 FFFB06 12 --set8 FFFB07 34
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB02 00 --set8 FFFB03 10 --set8 FFFC05 00 --set8 FFFC06 00 --set8 FFFC09 80 --set8 FFFB06 12 --set8 FFFB07 34
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB02 00 --set8 FFFB03 10 --set8 FFFC05 7F --set8 FFFC06 00 --set8 FFFC09 7F --set8 FFFB06 12 --set8 FFFB07 34
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB02 00 --set8 FFFB03 10 --set8 FFFC05 80 --set8 FFFC06 01 --set8 FFFC09 80 --set8 FFFB06 12 --set8 FFFB07 34
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 02 --set8 FFFB06 00 --set8 FFFB07 00
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 02 --set8 FFFB06 00 --set8 FFFB07 01
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 02 --set8 FFFB06 01 --set8 FFFB07 00
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 04 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF00 00 --set8 FFFF01 02
 * @sweep FFFF00 0 0 --set8 FFFB0A 00 --set8 FFFB0B 04 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFFF00 00 --set8 FFFF01 02
 * @mutant s/() == 0u) {/() != 0u) {/
 * @mutant s/0x40u);/0x41u);/
 * @mutant s/STEP, 2u/STEP, 4u/
 * @mutant s/^            sor1_w16(STEP, 4u);/            sor1_w16(STEP, 2u);/
 * @mutant s/0xFFFC06u) == 0u/0xFFFC06u) != 0u/
 * @mutant s/0xFFFC06u) == 0u \&\&/0xFFFC06u) != 2u \&\&/
 * @mutant s/0xFFFC05u) |/0xFFFC07u) |/
 * @mutant s/0xFFFC09u))/0xFFFC05u))/
 * @mutant s/\& 0x80u/\& 0xFFu/
 * @mutant s/(WAIT) == 0u) sor1_w16(STEP, 4u)/(WAIT) != 0u) sor1_w16(STEP, 4u)/
 * @mutant s/(WAIT) == 0u) sor1_w16(STEP, 4u)/(WAIT) == 0u) sor1_w16(STEP, 0u)/
 * @mutant s/case 2u:/case 6u:/
 * @mutant s/fade_out() == 0u/fade_out() != 0u/
 * @mutant s/0xFFFF00u, 4u/0xFFFF00u, 6u/
 * @mutant s/WAIT = 0xFFFB06/WAIT = 0xFFFB08/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_first_screen_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x008F44u, call, "sor1_first_screen_mode", 0u)
