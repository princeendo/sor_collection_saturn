/*
 * $017DFA sor1_boss_stand: the boss A0, its target A1, the bytes A2. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD909 00 --set8 FFB809 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 80 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB816 40 --set8 FFB817 00 --set8 FFD94C 00 --set8 FFD94D 80 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD800 10 --set8 FFD801 20 --set8 FFD802 30 --set8 FFD803 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFD900 56 --set8 FFD909 00 --set8 FFB809 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 80 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB816 40 --set8 FFB817 00 --set8 FFD94C 00 --set8 FFD94D 80 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD800 10 --set8 FFD801 20 --set8 FFD802 30 --set8 FFD803 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD909 00 --set8 FFB809 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 80 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB816 40 --set8 FFB817 00 --set8 FFD94C 00 --set8 FFD94D 80 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD800 10 --set8 FFD801 20 --set8 FFD802 30 --set8 FFD803 F0 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD909 00 --set8 FFB809 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 80 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB816 40 --set8 FFB817 00 --set8 FFD94C 00 --set8 FFD94D 80 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD800 F0 --set8 FFD801 20 --set8 FFD802 30 --set8 FFD803 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFD909 00 --set8 FFB809 FF --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 80 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB816 40 --set8 FFB817 00 --set8 FFD94C 00 --set8 FFD94D 80 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD800 10 --set8 FFD801 20 --set8 FFD802 30 --set8 FFD803 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg A2 FFFFD800
 * @mutant s/(target + 9u) \& 2u) == 0u/(target + 9u) \& 2u) != 0u/
 * @mutant s/^        x += aside;//
 * @mutant s/^        x -= aside;//
 * @mutant s/(boss + 9u) | 2u);/(boss + 9u) | 1u);/
 * @mutant s/boss + 0x4Cu/boss + 0x18u/
 * @mutant s/boss + 0x14u, sor1_r32(target + 0x14u/boss + 0x14u, sor1_r32(target + 0x18u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_stand(in->a[0], in->a[1], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x017DFAu, call, "sor1_boss_stand", 0u)
