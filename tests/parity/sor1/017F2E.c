/*
 * $017F2E sor1_boss_enter: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 81 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 07 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 80 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 07 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 81 --set8 FFB941 02 --set8 FFFA05 00 --set8 FFF50F 07 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 81 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 07 --set8 FFB980 01 --set8 FFBA00 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFBA80 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 81 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 07 --set8 FFB980 01 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFC880 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 81 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 07 --set8 FFB980 01 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFC900 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 00 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 03 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 00 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 04 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 01 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 03 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 00 --set8 FFB941 02 --set8 FFFA05 00 --set8 FFF50F 07 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFB940 81 --set8 FFB941 02 --set8 FFFA05 40 --set8 FFF50F 07 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFB980 56 --setreg A0 FFFFB900 --set8 FFBA80 56
 * @mutant s/i < 32u/i < 31u/
 * @mutant s/i < 32u/i < 33u/
 * @mutant s/ || (other \& 0xFFFFu) == (boss \& 0xFFFFu)//
 * @mutant s/0x5Du, 2u/0x5Du, 1u/
 * @mutant s/other + 0x5Du, 1u/other + 0x5Du, 2u/
 * @mutant s/0x7Fu/0xFFu/
 * @mutant s/\& 0x40u) == 0u) return/\& 0x40u) != 0u) return/
 * @mutant s/if (two != 0u || (uint8_t)/if ((uint8_t)/
 * @mutant s/(number + 1u)/(number + 0u)/
 * @mutant s/0x40u, 0u);$/0x40u, 1u);/
 * @mutant s/if (two == 0u) {/if (two != 0u) {/
 * @mutant s/^            break;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_enter(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x017F2Eu, call, "sor1_boss_enter", 0u)
