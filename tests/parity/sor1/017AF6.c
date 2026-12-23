/*
 * $017AF6 sor1_boss_distances: the boss A0, its target A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 01 --set8 FFD914 00 --set8 FFD915 41 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 FF --set8 FFD914 00 --set8 FFD915 3F --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD909 FF --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @mutant s/^    sor1_boss_x_to(boss, target);//
 * @mutant s/^    sor1_boss_depth_to(boss, target);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_distances(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x017AF6u, call, "sor1_boss_distances", 0u)
