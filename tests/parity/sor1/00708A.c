/*
 * $00708A sor1_five_colours: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA5E 00 --set8 FFFA5F 01
 * @sweep FFFF00 0 0 --set8 FFFA5E 00 --set8 FFFA5F 00
 * @sweep FFFF00 0 0 --set8 FFFA5E 01 --set8 FFFA5F 00
 * @sweep FFFF00 0 0 --set8 FFFA5E 02 --set8 FFFA5F 00
 * @sweep FFFF00 0 0 --set8 FFFA5E 03 --set8 FFFA5F 00
 * @sweep FFFF00 0 0 --set8 FFFA5E 04 --set8 FFFA5F 00
 * @mutant s/left < 0x80u/left == 0u/
 * @mutant s/0xFFFA5Fu, 3u/0xFFFA5Fu, 4u/
 * @mutant s/step >= 5u/step >= 4u/
 * @mutant s/step >= 5u/step >= 6u/
 * @mutant s/0x0070BAu + step \* 2u/0x0070BAu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_five_colours();
    return true;
}

SOR1_PARITY_ENTRY(0x00708Au, call, "sor1_five_colours", 0u)
