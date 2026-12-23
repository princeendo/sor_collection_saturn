/*
 * $0089D4 sor1_letters_again: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 0A --set8 FFF912 00 --set8 FFF913 05 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @mutant s/^    sor1_w16(LETTER, 0u);/    ;/
 * @mutant s/^    add_word(STEP, 2u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letters_again();
    return true;
}

SOR1_PARITY_ENTRY(0x0089D4u, call, "sor1_letters_again", 0u)
