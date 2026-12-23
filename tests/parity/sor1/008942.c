/*
 * $008942 sor1_letter_fade: no argument: the original sets A1 to $0089A8. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 04 --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 00 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 04 --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 01 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 04 --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 06 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 04 --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 07 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 04 --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 08 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10 --set8 FFFA01 00
 * @mutant s/level == 7u/level == 6u/
 * @mutant s/0x07C0u + sor1_data(text/0x27C0u + sor1_data(text/
 * @mutant s/level \* 0x222u/level * 0x220u/
 * @mutant s/^        add_word(STEP, 0xFFFEu);/        ;/
 * @mutant s/^        add_word(LETTER, 1u);/        ;/
 * @mutant s/^        level = 0u;/        ;/
 * @mutant s/add_word(FADED, 1u)/add_word(FADED, 2u)/
 * @mutant s/^    sor1_w8(0xFFFA01u, 1u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letter_fade(0x0089A8u);
    return true;
}

SOR1_PARITY_ENTRY(0x008942u, call, "sor1_letter_fade", 0u)
