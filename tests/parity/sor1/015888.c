/*
 * $015888 sor1_boss_animation_0: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD960 00 --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD960 FF --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 56 --set8 FFD960 00 --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 56 --set8 FFD960 FF --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFD960 00 --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFD960 FF --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD960 00 --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD960 FF --set8 FFD908 12 --set8 FFD909 34 --set8 FFD90A 05 --set8 FFD930 01 --setreg A0 FFFFD900
 * @mutant s/animation_face(boss, 0u)/animation_face(boss, 4u)/
 * @mutant s/sor1_boss_animation_face(boss, 0u)/sor1_boss_animation_away(boss, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_animation_0(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x015888u, call, "sor1_boss_animation_0", 0u)
