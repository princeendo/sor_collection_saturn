/*
 * $017EDC sor1_boss_strength: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB900 55 --set8 FFFFC6 00 --set8 FFFFC7 00 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 55 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 55 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 55 --set8 FFFFC6 00 --set8 FFFFC7 03 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 00 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 03 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 57 --set8 FFFFC6 00 --set8 FFFFC7 00 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 57 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 57 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 57 --set8 FFFFC6 00 --set8 FFFFC7 03 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 58 --set8 FFFFC6 00 --set8 FFFFC7 00 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 58 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 58 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 58 --set8 FFFFC6 00 --set8 FFFFC7 03 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 06 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 07 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 40 --set8 FFFF02 00 --set8 FFFF03 06 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB900 56 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFFA05 40 --set8 FFFF02 00 --set8 FFFF03 07 --setreg A0 FFFFB900
 * @mutant s/entry\[4\]/entry[3]/
 * @mutant s/value >>= 1/value >>= 0/
 * @mutant s/difficulty >= 2u/difficulty > 2u/
 * @mutant s/difficulty > 2u/difficulty >= 2u/
 * @mutant s/strength += 5u/strength += 4u/
 * @mutant s/\& 0x40u) == 0u) {/\& 0x40u) != 0u) {/
 * @mutant s/== 7u) strength/== 6u) strength/
 * @mutant s/strength += 2u/strength += 3u/
 * @mutant s/(value + 2u)/(value + 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_strength(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x017EDCu, call, "sor1_boss_strength", 0u)
