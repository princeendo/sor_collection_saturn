/*
 * $007B20 sor2_type6c_timer: $007B20: no register inputs, none read
 * after.
 *
 * @every 27
 * @sweep FFFC4C 0 16128 --step 256
 * @sweep FFFC4C 0 16128 --step 256 --set8 FFFA6C 00 --set8 FFFA6D 6C
 * @sweep FFFC4C 0 16128 --step 256 --set8 FFFA6C 00 --set8 FFFA6D 6C --or8 FFFA7E 01
 * @sweep FFFC4C 0 0 --set8 FFFA6C 00 --set8 FFFA6D 6C --set8 FFFC4C 00 --or8 FFFA7E 01
 * @sweep FFFC4C 0 0 --set8 FFFA6C 00 --set8 FFFA6D 6C --set8 FFFC4C 00 --set8 FFFA7E 00
 * @mutant s/(timer \& 0x3Eu)/(timer \& 0x3Fu)/
 * @mutant s/(uint8_t)(timer - 1u)/(uint8_t)(timer - 2u)/
 * @mutant s/sor2_w16(TIMER_VALUE, 0u);/sor2_w16(TIMER_VALUE, 1u);/
 * @mutant s/if (!running \&\& (sor2_r8/if (running \&\& (sor2_r8/
 * @mutant s/(running ? 2u : 0u)/(running ? 3u : 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_type6c_timer();
    return true;
}

SOR2_PARITY_ENTRY(0x007B20u, call, "sor2_type6c_timer", 5u)
