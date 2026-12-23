/*
 * $008A0C sor1_letter_fade_out: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0C --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 0E --set8 FFF463 EE --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0C --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0C --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 02 --set8 FFF463 22 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0C --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 00 --set8 FFF463 00 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @mutant s/- 0x222u/- 0x220u/
 * @mutant s/colour == 0u/colour == 0x222u/
 * @mutant s/0x0089A8u, sor1_r16(LETTER), 0x07C0u/0x0089A8u, 0u, 0x07C0u/
 * @mutant s/(LETTER), 0x07C0u/(LETTER), 0x07C1u/
 * @mutant s/0x0EEEu/0x0EECu/
 * @mutant s/^        add_word(STEP, 0xFFFEu);/        ;/
 * @mutant s/^        add_word(LETTER, 1u);/        ;/
 * @mutant s/^    sor1_w8(0xFFFA01u, 1u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letter_fade_out();
    return true;
}

SOR1_PARITY_ENTRY(0x008A0Cu, call, "sor1_letter_fade_out", 0u)
