/*
 * $0089F2 sor1_letter_fade_out_first: no argument: the original sets A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 00 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 02 --set8 FFF463 22 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 03 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 02 --set8 FFF463 22 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 00 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 00 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 0E --set8 FFF463 EE --set8 FFFA01 00
 * @mutant s/- 0x222u/- 0x444u/
 * @mutant s/TEXT_FIRST, 4u/TEXT_SECOND, 4u/
 * @mutant s/letter \* 2u/letter/
 * @mutant s/be16(command + 2)/be16(command)/
 * @mutant s/CELL, 0x07C0u/CELL, 0x27C0u/
 * @mutant s/(STEP) - 2u/(STEP) + 2u/
 * @mutant s/letter + 1u/letter + 2u/
 * @mutant s/colour = 0x0EEEu/colour = 0u/
 * @mutant s/^    sor1_w8(0xFFFA01u, 1u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letter_fade_out_first();
    return true;
}

SOR1_PARITY_ENTRY(0x0089F2u, call, "sor1_letter_fade_out_first", 0u)
