/*
 * $01881C sor1_bonus_sound: no argument, no result.
 *
 * @mutant s/0xBCu/0xBDu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_sound();
    return true;
}

SOR1_PARITY_ENTRY(0x01881Cu, call, "sor1_bonus_sound", 0u)
