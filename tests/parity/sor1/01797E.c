/*
 * $01797E sor1_boss_depth_close: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 00 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 07 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 08 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 0F --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 10 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 1F --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 20 --set8 FFB961 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 00 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 07 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 08 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 0F --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 10 --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 1F --set8 FFB961 FF --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 00 --set8 FFB953 20 --set8 FFB961 FF --setreg A0 FFFFB900
 * @mutant s/>= 0x20u ? 4/>= 0x21u ? 4/
 * @mutant s/>= 0x10u ? 2/>= 0x11u ? 2/
 * @mutant s/>= 8u ? 1/>= 9u ? 1/
 * @mutant s/!= 0u ? -speed : speed/== 0u ? -speed : speed/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_depth_close(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01797Eu, call, "sor1_boss_depth_close", 0u)
