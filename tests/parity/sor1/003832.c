/*
 * $003832 sor1_jump_speed: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB850 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB850 02 --setreg A0 FFB800
 * @mutant s/0x003842u/0x003846u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_jump_speed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003832u, call, "sor1_jump_speed", 0u)
