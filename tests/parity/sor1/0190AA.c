/*
 * $0190AA sor1_camera_move_y: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 40 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 00 --set8 FFE117 01 --set8 FFE118 80 --set8 FFE119 00 --set8 FFE126 00 --set8 FFE127 10 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 12 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 FF --set8 FFE117 FE --set8 FFE118 00 --set8 FFE119 00 --set8 FFE126 00 --set8 FFE127 10 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 12 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 FF --set8 FFE117 FE --set8 FFE118 80 --set8 FFE119 00 --set8 FFE126 00 --set8 FFE127 10 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 12 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 FF --set8 FFE117 FC --set8 FFE118 00 --set8 FFE119 00 --set8 FFE126 00 --set8 FFE127 10 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 7E --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 00 --set8 FFE117 02 --set8 FFE118 00 --set8 FFE119 00 --set8 FFE126 00 --set8 FFE127 10 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 7E --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 00 --set8 FFE117 01 --set8 FFE118 80 --set8 FFE119 00 --set8 FFE126 00 --set8 FFE127 10 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 7E --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 00 --set8 FFE117 04 --set8 FFE118 00 --set8 FFE119 00 --set8 FFE126 00 --set8 FFE127 10 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFE10E 00 --set8 FFE10F 02 --set8 FFE110 00 --set8 FFE111 00 --set8 FFE116 FF --set8 FFE117 FD --set8 FFE118 00 --set8 FFE119 00 --set8 FFE126 FF --set8 FFE127 F0 --set8 FFE128 00 --set8 FFE129 00 --set8 FFE122 00 --set8 FFE123 80 --set8 FFE124 00 --set8 FFE125 00 --set8 FFE102 C1 --set8 FFE103 23 --set8 FFE106 D2 --set8 FFE107 34 --setreg A1 FFFFE100
 * @mutant s/0x26u) < (int32_t)y/0x26u) <= (int32_t)y/
 * @mutant s/0x22u) > (int32_t)y/0x22u) >= (int32_t)y/
 * @mutant s/if (inside) //
 * @mutant s/0x12u, before/0x12u, y/
 * @mutant s/plane + 2u) \& 0x3FFFu/plane + 2u) \& 0x7FFFu/
 * @mutant s/plane + 6u) \& 0x3FFFu/plane + 6u) \& 0x7FFFu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_camera_move_y(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0190AAu, call, "sor1_camera_move_y", 0u)
