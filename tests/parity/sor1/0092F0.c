/*
 * $0092F0 sor1_enemy_off: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB1E 00 --set8 FFFB1F 02 --set8 FFFA68 02 --set8 FFFA05 08 --set8 FFFA61 11 --set8 FFFA62 22 --set8 FFFA63 33 --set8 FFFA64 44 --set8 FFFB14 55 --set8 FFFB15 66
 * @sweep FFFF00 0 0 --set8 FFFB1E 00 --set8 FFFB1F 01 --set8 FFFA68 01 --set8 FFFA05 08 --set8 FFFA61 11 --set8 FFFA62 22 --set8 FFFA63 33 --set8 FFFA64 44 --set8 FFFB14 55 --set8 FFFB15 66
 * @sweep FFFF00 0 0 --set8 FFFB1E 00 --set8 FFFB1F 01 --set8 FFFA68 02 --set8 FFFA05 F7 --set8 FFFA61 11 --set8 FFFA62 22 --set8 FFFA63 33 --set8 FFFA64 44 --set8 FFFB14 55 --set8 FFFB15 66
 * @sweep FFFF00 0 0 --set8 FFFB1E 00 --set8 FFFB1F 02 --set8 FFFA68 01 --set8 FFFA05 FF --set8 FFFA61 11 --set8 FFFA62 22 --set8 FFFA63 33 --set8 FFFA64 44 --set8 FFFB14 55 --set8 FFFB15 66
 * @sweep FFFF00 0 0 --set8 FFFB1E 01 --set8 FFFB1F 01 --set8 FFFA68 02 --set8 FFFA05 08 --set8 FFFA61 11 --set8 FFFA62 22 --set8 FFFA63 33 --set8 FFFA64 44 --set8 FFFB14 55 --set8 FFFB15 66
 * @mutant s/0xFFFA70u) + 1u/0xFFFA70u) + 2u/
 * @mutant s/here == 0u/here == 1u/
 * @mutant s/0xFFFA61u, 0u/0xFFFA61u, 1u/
 * @mutant s/0xFFFA62u, 0u/0xFFFA62u, 1u/
 * @mutant s/0xFFFA64u, 0u/0xFFFA64u, 1u/
 * @mutant s/0xFFFA6Fu) - 1u/0xFFFA6Fu) - 2u/
 * @mutant s/0xFFFA05u) \& 8u/0xFFFA05u) \& 9u/
 * @mutant s/left == 0u) {/(left \& 0xFFu) == 0u) {/
 * @mutant s/0xFFFB14u, 0u/0xFFFB14u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_enemy_off();
    return true;
}

SOR1_PARITY_ENTRY(0x0092F0u, call, "sor1_enemy_off", 0u)
