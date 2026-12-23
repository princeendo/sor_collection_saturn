/*
 * $0199C6 sor1_strips_map: the plane A1, the entry D0, the map A4. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE02E 00 --set8 FFE02F 50 --set8 FFE042 00 --set8 FFE043 02 --setreg D0 18 --setreg A1 FFFFE000 --setreg A4 00FF0000
 * @mutant s/plane + 0x44u, next/plane + 0x46u, next/
 * @mutant s/== 7u ? 0x140u : 0x150u/== 7u ? 0x150u : 0x150u/
 * @mutant s/== 7u ? 0x140u : 0x150u/== 7u ? 0x140u : 0x140u/
 * @mutant s/strip += 0x12u/strip += 0x10u/
 * @mutant s/0x2Eu) - 1u/0x2Eu) - 2u/
 * @mutant s/strip + 2u, next/strip, next/
 * @mutant s/0x42u) == 2u/0x42u) == 7u/
 * @mutant s/y < 6u/y < 5u/
 * @mutant s/x < 5u/x < 4u/
 * @mutant s/y \* 0x500u/y * 0x400u/
 * @mutant s/row < 16u/row < 15u/
 * @mutant s/row \* 0x50u/row * 0x40u/
 * @mutant s/row <= last_row/row < last_row/
 * @mutant s/row \* width/row * 0x130u/
 * @mutant s/to += (uint32_t)(int16_t)/(void)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_strips_map(in->a[1], (uint16_t)in->d[0], in->a[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x0199C6u, call, "sor1_strips_map", 0u)
