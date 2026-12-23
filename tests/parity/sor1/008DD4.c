/*
 * $008DD4 sor1_letter_start_last: no argument: the original sets A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 00 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 01 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 02 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 05 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 06 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFFA01 00
 * @mutant s/sor1_letter_start(TEXT_LAST)/sor1_letter_start(TEXT_SECOND)/
 * @mutant s/sor1_letter_start(TEXT_LAST)/sor1_letter_start(TEXT_FIRST)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letter_start_last();
    return true;
}

SOR1_PARITY_ENTRY(0x008DD4u, call, "sor1_letter_start_last", 0u)
