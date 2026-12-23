/*
 * $008DF2 sor1_ending_start_wait_first: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFF90E 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFB0C 00 --set8 FFFB0D 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFF90E 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFB0C 00 --set8 FFFB0D 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFF90E 00 --set8 FFFC05 7F --set8 FFFC09 80 --set8 FFFB0C 00 --set8 FFFB0D 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFF90E 01 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFB0C 00 --set8 FFFB0D 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFF90E 01 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFB0C 00 --set8 FFFB0D 00
 * @mutant s/^    next_step();//
 * @mutant s/^    sor1_ending_start_wait();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_start_wait_first();
    return true;
}

SOR1_PARITY_ENTRY(0x008DF2u, call, "sor1_ending_start_wait_first", 0u)
