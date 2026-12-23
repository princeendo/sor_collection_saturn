/*
 * $018AF8 sor1_planes_step: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 01 --set8 FFE100 00 --set8 FFE101 01 --set8 FFE00A 11 --set8 FFE00B 11 --set8 FFE00C 11 --set8 FFE00D 11 --set8 FFE016 00 --set8 FFE017 01 --set8 FFE018 00 --set8 FFE019 00 --set8 FFE10A 00 --set8 FFE10B 01 --set8 FFE10C 00 --set8 FFE10D 00 --set8 FFE116 00 --set8 FFE117 01 --set8 FFE118 00 --set8 FFE119 00 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 02 --set8 FFE100 00 --set8 FFE101 07 --set8 FFE00A 11 --set8 FFE00B 11 --set8 FFE00C 11 --set8 FFE00D 11 --set8 FFE016 00 --set8 FFE017 01 --set8 FFE018 00 --set8 FFE019 00 --set8 FFE10A 00 --set8 FFE10B 01 --set8 FFE10C 00 --set8 FFE10D 00 --set8 FFE116 00 --set8 FFE117 01 --set8 FFE118 00 --set8 FFE119 00 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 03 --set8 FFE100 00 --set8 FFE101 03 --set8 FFE00A 11 --set8 FFE00B 11 --set8 FFE00C 11 --set8 FFE00D 11 --set8 FFE016 00 --set8 FFE017 01 --set8 FFE018 00 --set8 FFE019 00 --set8 FFE10A 00 --set8 FFE10B 01 --set8 FFE10C 00 --set8 FFE10D 00 --set8 FFE116 00 --set8 FFE117 01 --set8 FFE118 00 --set8 FFE119 00 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFE100 00 --set8 FFE101 05 --set8 FFE00A 11 --set8 FFE00B 11 --set8 FFE00C 11 --set8 FFE00D 11 --set8 FFE016 00 --set8 FFE017 01 --set8 FFE018 00 --set8 FFE019 00 --set8 FFE10A 00 --set8 FFE10B 01 --set8 FFE10C 00 --set8 FFE10D 00 --set8 FFE116 00 --set8 FFE117 01 --set8 FFE118 00 --set8 FFE119 00 --set8 FFE08C 00 --set8 FFE08D 00 --set8 FFE18C 00 --set8 FFE18D 00
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 08 --set8 FFE100 00 --set8 FFE101 01 --set8 FFE00A 11 --set8 FFE00B 11 --set8 FFE00C 11 --set8 FFE00D 11 --set8 FFE016 00 --set8 FFE017 01 --set8 FFE018 00 --set8 FFE019 00 --set8 FFE10A 00 --set8 FFE10B 01 --set8 FFE10C 00 --set8 FFE10D 00 --set8 FFE116 00 --set8 FFE117 01 --set8 FFE118 00 --set8 FFE119 00 --set8 FFE08C 0F --set8 FFE08D FF
 * @mutant s/sor1_front_step(PLANE_A);//
 * @mutant s/sor1_back_step(PLANE_B);//
 * @mutant s/0xFF0000u, 0xFFEA00u, 0xFFEC40u/0xFF0002u, 0xFFEA00u, 0xFFEC40u/
 * @mutant s/0xFFEA00u, 0xFFEC40u/0xFFEA00u, 0xFFEC44u/
 * @mutant s/0xFF2000u, 0xFFEB20u/0xFF2002u, 0xFFEB20u/
 * @mutant s/0xFFEB20u, 0xFFECE0u/0xFFEB20u, 0xFFECE4u/
 * @mutant s/PLANE_A + 0x0Au, 0u/PLANE_A + 0x0Au, 1u/
 * @mutant s/PLANE_A + 0x16u, 0u/PLANE_A + 0x16u, 1u/
 * @mutant s/PLANE_B + 0x0Au, 0u/PLANE_B + 0x0Au, 1u/
 * @mutant s/PLANE_B + 0x16u, 0u/PLANE_B + 0x16u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_planes_step();
    return true;
}

SOR1_PARITY_ENTRY(0x018AF8u, call, "sor1_planes_step", 0u)
