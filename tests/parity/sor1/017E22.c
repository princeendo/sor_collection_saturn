/*
 * $017E22 sor1_boss_stand_behind: the boss A0, the target A1, the table A2. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD909 00 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFB809 00 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB812 45 --set8 FFB813 67 --set8 FFB814 00 --set8 FFB815 45 --set8 FFB816 67 --set8 FFB817 89 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 17D76
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD909 00 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFB809 02 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB812 45 --set8 FFB813 67 --set8 FFB814 00 --set8 FFB815 45 --set8 FFB816 67 --set8 FFB817 89 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 17D76
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFD909 00 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFB809 FD --set8 FFB810 01 --set8 FFB811 23 --set8 FFB812 45 --set8 FFB813 67 --set8 FFB814 00 --set8 FFB815 45 --set8 FFB816 67 --set8 FFB817 89 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 17D76
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD909 00 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFB809 02 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB812 45 --set8 FFB813 67 --set8 FFB814 00 --set8 FFB815 45 --set8 FFB816 67 --set8 FFB817 89 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 17DB0
 * @mutant /sor1_boss_stand_behind(/,/^}/s/\& 2u) != 0u/\& 2u) == 0u/
 * @mutant s/boss + 9u) | 2u/boss + 9u) | 1u/
 * @mutant s/x += aside/x += 0u/
 * @mutant s/x -= aside/x -= 0u/
 * @mutant s/boss + 0x10u, x/boss + 0x10u, x + 1u/
 * @mutant s/boss + 0x14u, sor1_r32(target + 0x14u)/boss + 0x14u, sor1_r32(target + 0x10u)/
 * @mutant s/boss + 0x18u, sor1_r32(boss + 0x4Cu)/boss + 0x18u, sor1_r32(boss + 0x48u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_stand_behind(in->a[0], in->a[1], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x017E22u, call, "sor1_boss_stand_behind", 0u)
