/*
 * $0179AC sor1_boss_depth_keep: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 00 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 07 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 08 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 11 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 12 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 15 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 16 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 19 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 1A --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 1F --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 20 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 00 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 07 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 08 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 11 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 12 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 15 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 16 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 19 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 1A --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 1F --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 20 --set8 FFB961 FF --setreg A0 FFFFB900
 * @mutant s/sor1_r8(boss + 0x61u) != 0u || apart_by/apart_by/
 * @mutant s/apart_by < 8u) speed/apart_by < 9u) speed/
 * @mutant s/>= 0x20u) speed = 4/>= 0x21u) speed = 4/
 * @mutant s/>= 0x1Au/>= 0x1Bu/
 * @mutant s/>= 0x16u/>= 0x17u/
 * @mutant s/>= 0x12u ? 0/>= 0x13u ? 0/
 * @mutant s/speed = -4/speed = -3/
 * @mutant s/? 0 : -1;$/? 0 : -2;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_depth_keep(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0179ACu, call, "sor1_boss_depth_keep", 0u)
