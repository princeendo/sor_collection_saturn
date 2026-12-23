/*
 * $008DF6 sor1_ending_start_wait: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF90E 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFF910 00 --set8 FFF911 18
 * @sweep FFFF00 0 0 --set8 FFF90E 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFF910 00 --set8 FFF911 18
 * @sweep FFFF00 0 0 --set8 FFF90E 01 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFF910 00 --set8 FFF911 18
 * @sweep FFFF00 0 0 --set8 FFF90E 01 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFF910 00 --set8 FFF911 18
 * @sweep FFFF00 0 0 --set8 FFF90E 00 --set8 FFFC05 7F --set8 FFFC09 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFF910 00 --set8 FFF911 18
 * @mutant s/!= 0u ? 0xFFFC09u/== 0u ? 0xFFFC09u/
 * @mutant s/\& 0x80u) == 0u) return/\& 0xFFu) == 0u) return/
 * @mutant s/0x40u);/0x41u);/
 * @mutant s/0xE0u/0xE1u/
 * @mutant s/^    next_step();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_start_wait();
    return true;
}

SOR1_PARITY_ENTRY(0x008DF6u, call, "sor1_ending_start_wait", 0u)
