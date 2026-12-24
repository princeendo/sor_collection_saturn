/*
 * $019332 sor1_back_step: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 00 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 00 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFA1C 00 --set8 FFFA1B 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 01 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 01 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFA1C 00 --set8 FFFA1B 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 01 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE002 81 --set8 FFE003 23 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 02 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 03 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFFA15 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 03 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFFA15 01 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 03 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 01 --set8 FFE127 23 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFFA15 01 --set8 FFFB36 12 --set8 FFFB37 34 --set8 FFFA14 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 04 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 04 --set8 FFE10F 00 --set8 FFE126 00 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE122 07 --set8 FFE123 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 04 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 04 --set8 FFE10F F0 --set8 FFE126 00 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE122 07 --set8 FFE123 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 04 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 04 --set8 FFE10F EF --set8 FFE126 00 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE122 07 --set8 FFE123 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 05 --set8 FFE102 04 --set8 FFE103 00 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE18C 08 --set8 FFE18D 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 05 --set8 FFE102 04 --set8 FFE103 00 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE18C 02 --set8 FFE18D 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 06 --set8 FFE102 02 --set8 FFE103 F0 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE18C 04 --set8 FFE18D 00 --set8 FFE11A 07 --set8 FFE11B 00 --set8 FFE11E 00 --set8 FFE11F 00 --set8 FFFA61 01 --set8 FFFA63 00 --set8 FFFA05 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 06 --set8 FFE102 02 --set8 FFE103 EF --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE18C 04 --set8 FFE18D 00 --set8 FFE11A 07 --set8 FFE11B 00 --set8 FFE11E 00 --set8 FFE11F 00 --set8 FFFA61 01 --set8 FFFA63 00 --set8 FFFA05 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 06 --set8 FFE102 03 --set8 FFE103 10 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE18C 04 --set8 FFE18D 00 --set8 FFE11A 07 --set8 FFE11B 00 --set8 FFE11E 00 --set8 FFE11F 00 --set8 FFFA61 01 --set8 FFFA63 00 --set8 FFFA05 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 06 --set8 FFE102 01 --set8 FFE103 00 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFE18C 04 --set8 FFE18D 00 --set8 FFE11A 07 --set8 FFE11B 00 --set8 FFE11E 00 --set8 FFE11F 00 --set8 FFFA61 01 --set8 FFFA63 00 --set8 FFFA05 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 07 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 10 --set8 FFE126 00 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE122 07 --set8 FFE123 00 --set8 FFE194 00 --set8 FFE195 02 --set8 FFE19E 03 --set8 FFE19F 21 --set8 FFE1A2 01 --set8 FFE1A3 00 --set8 FFE090 44 --set8 FFE091 44 --set8 FFE09E 55 --set8 FFE09F 55 --set8 FFE0A2 66 --set8 FFE0A3 66 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 07 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 10 --set8 FFE126 00 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE122 07 --set8 FFE123 00 --set8 FFE194 00 --set8 FFE195 02 --set8 FFE19E 03 --set8 FFE19F 21 --set8 FFE1A2 00 --set8 FFE1A3 FF --set8 FFE090 44 --set8 FFE091 44 --set8 FFE09E 55 --set8 FFE09F 55 --set8 FFE0A2 66 --set8 FFE0A3 66 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 07 --set8 FFE102 02 --set8 FFE103 00 --set8 FFE104 11 --set8 FFE105 22 --set8 FFE10E 01 --set8 FFE10F 10 --set8 FFE126 00 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1C 01 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE122 07 --set8 FFE123 00 --set8 FFE194 00 --set8 FFE195 02 --set8 FFE19E 03 --set8 FFE19F 21 --set8 FFE1A2 02 --set8 FFE1A3 00 --set8 FFE090 44 --set8 FFE091 44 --set8 FFE09E 55 --set8 FFE09F 55 --set8 FFE0A2 66 --set8 FFE0A3 66 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE100 00 --set8 FFE101 05 --set8 FFE102 04 --set8 FFE103 00 --set8 FFE10E 01 --set8 FFE10F 23 --set8 FFE126 03 --set8 FFE127 00 --set8 FFFA1D 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA1C 00 --set8 FFFA1B 00 --set8 FFD100 00 --set8 FFE18C 08 --set8 FFE18D 00 --set8 FFE190 01 --set8 FFE191 00 --setreg A1 FFFFE100
 * @mutant s/0xFF5400u/0xFF5404u/
 * @mutant s/!= 4u) sor1_w32(plane + 0x0Eu, sor1/!= 5u) sor1_w32(plane + 0x0Eu, sor1/
 * @mutant s/^        sor1_w32(plane + 6u, sor1_r32(plane + 2u));$//
 * @mutant s/== 0u ? x : x >> 2/== 1u ? x : x >> 2/
 * @mutant s/x >> 2/x >> 1/
 * @mutant s/const int16_t x = (int16_t)/const uint16_t x = /
 * @mutant /^void sor1_back_step(/,/^}/{/case 1:/,/return;$/s/note_x(plane);//;}
 * @mutant s/^        sor1_ripple_step();$//
 * @mutant /^void sor1_back_step(/,/^}/{/case 3:/,/return;$/s/0xFFFA15u) != 0u/0xFFFA15u) == 0u/;}
 * @mutant s/plane + 0x0Eu) == sor1_r16(plane + 0x26u)/plane + 0x0Eu) != sor1_r16(plane + 0x26u)/
 * @mutant s/0xFFFA15u, 0u/0xFFFA15u, 2u/
 * @mutant /^void sor1_back_step(/,/^}/{/case 3:/,/return;$/s/0xFFFB36u, 0u/0xFFFB36u, 1u/;}
 * @mutant /^void sor1_back_step(/,/^}/{/case 3:/,/return;$/s/0xFFFA14u, 1u/0xFFFA14u, 2u/;}
 * @mutant s/0xFFFF0000u/0xFFFE0000u/
 * @mutant /^void sor1_back_step(/,/^}/s/^        sor1_w32(plane + 0x22u, sor1_r32(plane + 0x0Eu));$//
 * @mutant /^void sor1_back_step(/,/^}/{/case 3:/,/return;$/s/note_y(plane);//;}
 * @mutant /^void sor1_back_step(/,/^}/{/case 4:/,/return;$/s/0x00100000u/0x00110000u/;}
 * @mutant /^void sor1_back_step(/,/^}/{/case 4:/,/return;$/s/note_y(plane);/note_x(plane);/;}
 * @mutant s/>= 0x500u/> 0x500u/
 * @mutant s/>= 0x500u/>= 0x4FFu/
 * @mutant s/sor1_w16(plane, 5u)/sor1_w16(plane, 6u)/
 * @mutant /^void sor1_back_step(/,/^}/{/case 5:/,/return;$/s/0xFFF00000u/0xFFF10000u/;}
 * @mutant /^void sor1_back_step(/,/^}/{/case 5:/,/return;$/s/make_5(plane);//;}
 * @mutant /^void sor1_back_step(/,/^}/{/case 5:/,/return;$/s/note_x(plane);//;}
 * @mutant /^void sor1_back_step(/,/^}/{/case 6:/,/return;$/s/0x00100000u/0x00110000u/;}
 * @mutant /^void sor1_back_step(/,/^}/{/case 6:/,/return;$/s/!= 0u) sor1_patterns/== 0u) sor1_patterns/;}
 * @mutant s/< 0x300u) return/<= 0x300u) return/
 * @mutant s/< 0x300u) return/< 0x2FFu) return/
 * @mutant s/PLANE_A + 2u, 0x300u/PLANE_A + 2u, 0x301u/
 * @mutant s/plane + 0x1Au, 0x300u/plane + 0x1Au, 0x301u/
 * @mutant s/plane + 0x1Eu, 0x300u/plane + 0x1Eu, 0x301u/
 * @mutant s/PLANE_A + 0x1Au, 0x300u/PLANE_A + 0x1Au, 0x301u/
 * @mutant s/PLANE_A + 0x1Eu, 0x300u/PLANE_A + 0x1Eu, 0x301u/
 * @mutant s/^        sor1_w16(plane + 2u, 0x300u);$//
 * @mutant s/sor1_w16(plane, 7u)/sor1_w16(plane, 8u)/
 * @mutant s/PLANE_A + 0xA6u, 1u/PLANE_A + 0xA6u, 2u/
 * @mutant /^void sor1_back_step(/,/^}/{/case 7:/,/return;$/s/0xFFF00000u/0xFFF10000u/;}
 * @mutant s/plane + 0xA2u) < sor1/plane + 0xA2u) <= sor1/
 * @mutant s/plane + 0x22u, sor1_r32(plane + 0x9Eu)/plane + 0x22u, sor1_r32(plane + 0xA2u)/
 * @mutant /^void sor1_back_step(/,/^}/s/sor1_r16(plane + 0x94u)/sor1_r16(plane + 0x96u)/
 * @mutant s/PLANE_A + 0x9Eu/PLANE_A + 0x9Au/
 * @mutant s/PLANE_A + 0xA2u/PLANE_A + 0xA6u/
 * @mutant s/PLANE_A + 0x90u/PLANE_A + 0x92u/
 * @mutant /^void sor1_back_step(/,/^}/s/make_player_mark(plane);//
 * @mutant s/stage == 6u ? 0xFFC0u : x/x/
 * @mutant s/0xFFC0u : x/0xFFC1u : x/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_back_step(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x019332u, call, "sor1_back_step", 0u)
