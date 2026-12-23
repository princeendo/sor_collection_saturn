/*
 * $009250 sor1_credits_mode_start: no argument. No result.
 *
 * @through-waits
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @mutant / sor1_credits_mode_start(/,/^}/s/^    screen_off();/    ;/
 * @mutant / sor1_credits_mode_start(/,/^}/s/^    sor1_vdp_clear();/    ;/
 * @mutant / sor1_credits_mode_start(/,/^}/s/^    sor1_credits_load();/    ;/
 * @mutant / sor1_credits_mode_start(/,/^}/s/^    sor1_pads_ignore();/    ;/
 * @mutant / sor1_credits_mode_start(/,/^}/s/^    screen_on();/    ;/
 * @mutant / sor1_credits_mode_start(/,/^}/s/^    next_mode();/    ;/
 * @mutant / sor1_credits_mode_start(/,/^}/s/^    sor1_credits_mode();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_credits_mode_start();
    return true;
}

SOR1_PARITY_ENTRY(0x009250u, call, "sor1_credits_mode_start", 0u)
