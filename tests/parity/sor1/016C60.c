/*
 * $016C60 sor1_part_step: the part A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD96E B9 --set8 FFD96F 00 --set8 FFB930 02 --set8 FFB90A 03 --set8 FFB909 00 --set8 FFD900 98 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD96E B9 --set8 FFD96F 00 --set8 FFB930 02 --set8 FFB90A 0C --set8 FFB909 00 --set8 FFD900 98 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD96E B9 --set8 FFD96F 00 --set8 FFB930 02 --set8 FFB90A 05 --set8 FFB909 00 --set8 FFD900 98 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD96E B9 --set8 FFD96F 00 --set8 FFB930 01 --set8 FFB90A 03 --set8 FFB909 00 --set8 FFD900 98 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD96E B9 --set8 FFD96F 00 --set8 FFB930 03 --set8 FFB90A 03 --set8 FFB909 00 --set8 FFD900 98 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD96E B9 --set8 FFD96F 00 --set8 FFB930 00 --set8 FFB90A 03 --set8 FFB909 00 --set8 FFD900 98 --setreg A0 FFFFD900
 * @mutant s/== 2u) sor1_part/>= 2u) sor1_part/
 * @mutant s/== 2u) sor1_part/<= 2u) sor1_part/
 * @mutant s/part + 0x6Eu);/part + 0x64u);/
 * @mutant s/else sor1_object_clear(part);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_part_step(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x016C60u, call, "sor1_part_step", 0u)
