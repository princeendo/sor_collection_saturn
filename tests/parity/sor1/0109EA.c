/*
 * $0109EA sor1_second_strength_off: no argument, no result. No route runs it: captured at $004E6C.
 *
 * @capture-at 004E6C
 * @sweep FFFF00 0 0 --set8 FFB8B2 00 --set8 FFB8B3 50
 * @sweep FFFF00 0 0 --set8 FFB8B2 00 --set8 FFB8B3 23
 * @mutant s/0xFFB880u, 0xFFB0u/0xFFB800u, 0xFFB0u/
 * @mutant s/0xFFB880u, 0xFFB0u/0xFFB880u, 0xFFB8u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_second_strength_off();
    return true;
}

SOR1_PARITY_ENTRY(0x0109EAu, call, "sor1_second_strength_off", 0u)
