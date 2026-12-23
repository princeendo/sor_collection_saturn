/*
 * $0091D4 sor1_ending_mode_start: no argument. No result.
 *
 * @through-waits
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFD7F 55
 * @mutant / sor1_ending_mode_start(/,/^}/s/507u/506u/
 * @mutant / sor1_ending_mode_start(/,/^}/s/0xFFFF06u, 2u/0xFFFF06u, 1u/
 * @mutant / sor1_ending_mode_start(/,/^}/s/^    sor1_ending_load();/    ;/
 * @mutant / sor1_ending_mode_start(/,/^}/s/0x91u/0x92u/
 * @mutant / sor1_ending_mode_start(/,/^}/s/^    screen_off();/    ;/
 * @mutant / sor1_ending_mode_start(/,/^}/s/^    screen_on();/    ;/
 * @mutant / sor1_ending_mode_start(/,/^}/s/^    next_mode();/    ;/
 * @mutant / sor1_ending_mode_start(/,/^}/s/^    sor1_ending_mode();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_mode_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0091D4u, call, "sor1_ending_mode_start", 0u)
