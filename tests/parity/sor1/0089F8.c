/*
 * $0089F8 sor1_letter_white_second: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 00 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 03 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 04 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 14 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 15 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 16 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @mutant s/^    sor1_w16(LETTER_COLOUR, 0x0EEEu);/    sor1_w16(LETTER_COLOUR, 0x0CCCu);/
 * @mutant s/^    sor1_w8(0xFFFA01u, 1u);/    ;/
 * @mutant s/sor1_letter_start(TEXT_SECOND)/sor1_letter_start(TEXT_FIRST)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letter_white_second();
    return true;
}

SOR1_PARITY_ENTRY(0x0089F8u, call, "sor1_letter_white_second", 0u)
