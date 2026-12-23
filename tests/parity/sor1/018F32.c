/*
 * $018F32 sor1_part_next_lift: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA0D 00 --set8 FFFF04 00 --set8 FFFF05 01 --set8 FFFA14 00 --set8 FFFA12 00 --set8 FFFA13 00 --set8 FFFB36 12 --set8 FFFB37 34 --set8 FFFA16 33 --set8 FFFC20 11 --set8 FFFC21 22 --set8 FFFC22 33 --set8 FFFC23 44 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFA0D FE --set8 FFFF04 00 --set8 FFFF05 01 --set8 FFFA14 00 --set8 FFFA12 00 --set8 FFFA13 00 --set8 FFFB36 12 --set8 FFFB37 34 --set8 FFFA16 33 --set8 FFFC20 11 --set8 FFFC21 22 --set8 FFFC22 33 --set8 FFFC23 44 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFA0D 01 --set8 FFFF04 00 --set8 FFFF05 01 --set8 FFFA14 00 --set8 FFFA12 00 --set8 FFFA13 00 --set8 FFFB36 12 --set8 FFFB37 34 --set8 FFFA16 33 --set8 FFFC20 11 --set8 FFFC21 22 --set8 FFFC22 33 --set8 FFFC23 44 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFA0D FF --set8 FFFF04 00 --set8 FFFF05 01 --set8 FFFA14 00 --set8 FFFA12 00 --set8 FFFA13 00 --set8 FFFB36 12 --set8 FFFB37 34 --set8 FFFA16 33 --set8 FFFC20 11 --set8 FFFC21 22 --set8 FFFC22 33 --set8 FFFC23 44 --set8 FFFF02 00 --set8 FFFF03 06
 * @mutant /^void sor1_part_next_lift(/,/^}/s/flags \& 0xFEu/flags/
 * @mutant /^void sor1_part_next_lift(/,/^}/s/(flags \& 1u) == 0u/(flags \& 3u) == 0u/
 * @mutant /^void sor1_part_next_lift(/,/^}/s/0xFFFF04u) + 1u/0xFFFF04u) + 2u/
 * @mutant /^void sor1_part_next_lift(/,/^}/s/0xFFFA14u, 1u/0xFFFA14u, 2u/
 * @mutant s/0x0202u/0x0201u/
 * @mutant /^void sor1_part_next_lift(/,/^}/s/0xFFFB36u, 0u/0xFFFB36u, 1u/
 * @mutant s/0xFFFA16u, 0u/0xFFFA16u, 1u/
 * @mutant s/0xFFFC20u, 0u/0xFFFC20u, 1u/
 * @mutant /^void sor1_part_next_lift(/,/^}/s/^    sor1_time_start();$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_part_next_lift();
    return true;
}

SOR1_PARITY_ENTRY(0x018F32u, call, "sor1_part_next_lift", 0u)
