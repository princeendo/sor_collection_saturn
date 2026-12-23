/*
 * $00C58C sor1_colours_turn: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 30 00 --set8 54 00 --set8 55 01 --set8 58 00 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 01 --set8 54 00 --set8 55 02 --set8 58 00 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 01 --set8 54 00 --set8 55 01 --set8 58 00 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 01 --set8 54 00 --set8 55 01 --set8 58 01 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 01 --set8 54 00 --set8 55 01 --set8 58 02 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 01 --set8 54 00 --set8 55 01 --set8 58 03 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 01 --set8 54 00 --set8 55 01 --set8 58 04 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 02 --set8 54 00 --set8 55 02 --set8 58 00 --set8 1 00 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 30 02 --set8 54 00 --set8 55 01 --set8 58 01 --set8 1 00 --set8 FFFA01 00
 * @mutant s/state == 0u/state == 9u/
 * @mutant s/object + 1u) | 1u/object + 1u) | 2u/
 * @mutant s/        sor1_w16(object + 0x54u, 5u);/        sor1_w16(object + 0x54u, 6u);/
 * @mutant s/^    sor1_w16(object + 0x54u, 5u);/    sor1_w16(object + 0x54u, 7u);/
 * @mutant s/0x54u) - 1u/0x54u) - 2u/
 * @mutant s/if (state == 2u)/if (state >= 1u)/
 * @mutant s/object + 0x30u, 1u/object + 0x30u, 3u/
 * @mutant s/set < 3u/set < 2u/
 * @mutant s/set + 1u/set + 2u/
 * @mutant s/0x03F556u + set \* 24u/0x03F556u + set * 12u/
 * @mutant s/i < 24u/i < 20u/
 * @mutant s/0xFFF402u/0xFFF404u/
 * @mutant s/0xFFFA01u, 1u/0xFFFA01u, 2u/
 * @mutant s/0x58u, 0u/0x58u, 1u/
 * @mutant s/60u/61u/
 * @mutant s/0x30u, 2u/0x30u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_colours_turn(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C58Cu, call, "sor1_colours_turn", 0u)
