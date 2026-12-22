/*
 * $018ECA sor1_floor_shake: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA12 01 --set8 FFFA13 05 --set8 FFFA14 00 --set8 FFFA15 07 --set8 FFFA16 00 --set8 FFFB36 00 --set8 FFFB37 00 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFA12 02 --set8 FFFA13 05 --set8 FFFA14 01 --set8 FFFA15 07 --set8 FFFA16 00 --set8 FFFB36 00 --set8 FFFB37 00 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFA12 01 --set8 FFFA13 05 --set8 FFFA14 01 --set8 FFFA15 07 --set8 FFFA16 00 --set8 FFFB36 00 --set8 FFFB37 00 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFA12 01 --set8 FFFA13 05 --set8 FFFA14 01 --set8 FFFA15 07 --set8 FFFA16 00 --set8 FFFB36 00 --set8 FFFB37 01 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFA12 01 --set8 FFFA13 05 --set8 FFFA14 01 --set8 FFFA15 07 --set8 FFFA16 00 --set8 FFFB36 00 --set8 FFFB37 02 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFA12 01 --set8 FFFA13 05 --set8 FFFA14 01 --set8 FFFA15 07 --set8 FFFA16 01 --set8 FFFB36 00 --set8 FFFB37 02 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFA12 01 --set8 FFFA13 05 --set8 FFFA14 01 --set8 FFFA15 07 --set8 FFFA16 00 --set8 FFFB36 00 --set8 FFFB37 02 --set8 FFFF04 00 --set8 FFFF05 04 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFA12 01 --set8 FFFA13 05 --set8 FFFA14 01 --set8 FFFA15 07 --set8 FFFA16 00 --set8 FFFB36 00 --set8 FFFB37 05 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFA27 00 --set8 FFE10E 01 --set8 FFE10F 00 --set8 FFE126 12 --set8 FFE127 34 --setreg A1 FFFFE100
 * @mutant s/left != 0u ? left :/left != 1u ? left :/
 * @mutant s/step < 3u/step < 2u/
 * @mutant s/step < 3u/step < 4u/
 * @mutant s/0xFFFA27u, 1u/0xFFFA27u, 0u/
 * @mutant s/0x018F2Cu + step/0x018F2Au + step/
 * @mutant s/0xFFFA14u, 0u/0xFFFA14u, 1u/
 * @mutant s/0xFFFA16u) != 0u) return/0xFFFA16u) == 9u) return/
 * @mutant s/0xFFFA16u, 1u/0xFFFA16u, 0u/
 * @mutant s/0xFFFA15u, 1u/0xFFFA15u, 0u/
 * @mutant s/0xFFFF04u) \* 2u/0xFFFF04u) * 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_floor_shake(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x018ECAu, call, "sor1_floor_shake", 0u)
