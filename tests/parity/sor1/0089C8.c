/*
 * $0089C8 sor1_letters_wait: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08 --set8 FFF912 00 --set8 FFF913 01 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 01
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08 --set8 FFF912 00 --set8 FFF913 01 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 02
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 08 --set8 FFF912 00 --set8 FFF913 01 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 00
 * @mutant s/add_word(WAIT, 0xFFFFu)/add_word(WAIT, 0xFFFEu)/
 * @mutant s/(WAIT) == 0u/(WAIT) != 0u/
 * @mutant s/== 0u) add_word(STEP, 2u)/== 0u) add_word(STEP, 4u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letters_wait();
    return true;
}

SOR1_PARITY_ENTRY(0x0089C8u, call, "sor1_letters_wait", 0u)
