/*
 * $009152 sor1_restart_check: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFC06 01 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 01 --set8 FFFC06 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFB06 01 --set8 FFFB07 00 --set8 FFFC06 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 01 --set8 FFFC06 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 01 --set8 FFFC06 01 --set8 FFFC05 80 --set8 FFFC09 80 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFB06 00 --set8 FFFB07 01 --set8 FFFC06 00 --set8 FFFC05 7F --set8 FFFC09 7F --set8 FFFF00 00 --set8 FFFF01 14
 * @mutant s/(0xFFFB06u) != 0u/(0xFFFB06u) == 0u/
 * @mutant s/sor1_r8(0xFFFC06u) != 0u ||/false ||/
 * @mutant s/ | sor1_r8(0xFFFC09u)//
 * @mutant s/sor1_r8(0xFFFC05u) | //
 * @mutant s/0xFFFF00u, 0u/0xFFFF00u, 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_restart_check();
    return true;
}

SOR1_PARITY_ENTRY(0x009152u, call, "sor1_restart_check", 0u)
