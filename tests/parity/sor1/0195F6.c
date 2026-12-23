/*
 * $0195F6 sor1_time_start: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 03 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 05 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFF04 00 --set8 FFFF05 03 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFF04 00 --set8 FFFF05 05 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFF04 00 --set8 FFFF05 03 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFF04 00 --set8 FFFF05 05 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF04 00 --set8 FFFF05 02 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF04 00 --set8 FFFF05 03 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF04 00 --set8 FFFF05 05 --set8 FFFB00 77 --set8 FFFB01 77 --set8 FFFB58 00 --set8 FFFB59 00
 * @mutant s/stage < 4u/stage < 5u/
 * @mutant s/stage < 4u/stage < 3u/
 * @mutant s/0xFFFF04u) < 3u/0xFFFF04u) < 4u/
 * @mutant s/0xFFFF04u) < 3u/0xFFFF04u) < 2u/
 * @mutant s/time = 0x50u/time = 0x51u/
 * @mutant s/time = 0x40u/time = 0x41u/
 * @mutant s/time = 0x60u/time = 0x61u/
 * @mutant s/0x5Au);/0x5Bu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    (void)ref;
    sor1_time_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0195F6u, call, "sor1_time_start", 0u)
