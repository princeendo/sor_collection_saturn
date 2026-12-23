/*
 * $017238 sor1_part_join: the boss A0, the part A1, the animations D2, the animation D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD964 B8 --set8 FFD965 80 --set8 FFD96E 12 --set8 FFD96F 34 --set8 FFB900 98 --set8 FFB901 00 --set8 FFB964 00 --set8 FFB965 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900 --setreg D2 2E44A --setreg D0 24
 * @sweep FFFF00 0 0 --set8 FFD964 B8 --set8 FFD965 80 --set8 FFD96E 12 --set8 FFD96F 34 --set8 FFB900 98 --set8 FFB901 00 --set8 FFB964 00 --set8 FFB965 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900 --setreg D2 2EF62 --setreg D0 38
 * @mutant s/part + 0x6Eu, (uint16_t)boss/part + 0x6Eu, (uint16_t)part/
 * @mutant s/boss + 0x6Eu, (uint16_t)part/boss + 0x6Eu, (uint16_t)boss/
 * @mutant s/part + 0x64u, sor1_r16(boss + 0x64u/part + 0x64u, sor1_r16(boss + 0x62u/
 * @mutant s/part + 1u, 0x0Cu/part + 1u, 0x08u/
 * @mutant s/(part, animations, offset)/(part, animations, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_part_join(in->a[0], in->a[1], in->d[2], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x017238u, call, "sor1_part_join", 0u)
