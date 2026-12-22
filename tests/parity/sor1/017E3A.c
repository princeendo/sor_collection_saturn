/*
 * $017E3A sor1_boss_beside: the boss A0, the bytes A2; the distance D1.
 *
 * @sweep FFFF00 0 0 --set8 FFB900 55 --set8 FFFF80 10 --set8 FFFF81 F0 --set8 FFFF82 7F --set8 FFFF83 80 --setreg A0 FFFFB900 --setreg A2 FFFFFF80
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFF80 10 --set8 FFFF81 F0 --set8 FFFF82 7F --set8 FFFF83 80 --setreg A0 FFFFB900 --setreg A2 FFFFFF80
 * @sweep FFFF00 0 0 --set8 FFB900 57 --set8 FFFF80 10 --set8 FFFF81 F0 --set8 FFFF82 7F --set8 FFFF83 80 --setreg A0 FFFFB900 --setreg A2 FFFFFF80
 * @sweep FFFF00 0 0 --set8 FFB900 58 --set8 FFFF80 10 --set8 FFFF81 F0 --set8 FFFF82 7F --set8 FFFF83 80 --setreg A0 FFFFB900 --setreg A2 FFFFFF80
 * @mutant s/(int32_t)(int8_t)sor1_data(table/(int32_t)sor1_data(table/
 * @mutant s/0\] << 16/0] << 8/
 * @mutant s/- 0x55u), 1u)\[0\] <</- 0x54u), 1u)[0] <</
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_boss_beside(in->a[0], in->a[2]) == ref->end.d[1];
}

SOR1_PARITY_ENTRY(0x017E3Au, call, "sor1_boss_beside", 0u)
