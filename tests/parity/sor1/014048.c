/*
 * $014048 sor1_aim_turn: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD908 FF --set8 FFD909 FF --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 00 --set8 FFB811 FF --set8 FFB812 FF --set8 FFB813 FF --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 01 --set8 FFB812 00 --set8 FFB813 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD908 00 --set8 FFD909 03 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 00 --set8 FFB811 80 --set8 FFB812 00 --set8 FFB813 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD908 12 --set8 FFD909 35 --setreg A0 FFD900
 * @mutant s/\& 0xFFFCu/\& 0xFFFDu/
 * @mutant s/!= 0u ? 2u : 0u)))/== 0u ? 2u : 0u)))/
 * @mutant s/0x80000000u) != 0u ? 2u/0x80000000u) != 0u ? 3u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_aim_turn(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x014048u, call, "sor1_aim_turn", 0u)
