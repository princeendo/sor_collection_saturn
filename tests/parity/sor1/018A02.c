/*
 * $018A02 sor1_bonus_lines: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA4F 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFA4F 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFA4F 02 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFA4F 02 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFA4F 02 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFA4F 02 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 02
 * @sweep FFFF00 0 0 --set8 FFFA4F 02 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF18 03
 * @mutant s/0xFFFA4Fu, 0u/0xFFFA4Fu, 1u/
 * @mutant s/if (what == 0u) return;/(void)0;/
 * @mutant s/what == 1u) {/what == 2u) {/
 * @mutant s/sor1_tilemaps(2u)/sor1_tilemaps(8u)/
 * @mutant s/0x018A6Au, 2u/0x018A6Au, 1u/
 * @mutant s/!= 7u) return/== 7u) return/
 * @mutant s/(void)sor1_line_send(list);/(void)list;/
 * @mutant s/playing >= 2u) sor1/playing > 2u) sor1/
 * @mutant s/playing != 2u) (void)/playing != 1u) (void)/
 * @mutant s/sor1_line_send(0x018A7Au)/sor1_line_send(0x018A7Eu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_lines();
    return true;
}

SOR1_PARITY_ENTRY(0x018A02u, call, "sor1_bonus_lines", 0u)
