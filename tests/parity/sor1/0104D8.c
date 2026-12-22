/*
 * $0104D8 sor1_random: no argument; the number D0.
 *
 * @sweep FFFF00 0 0 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 00
 * @sweep FFFF00 0 0 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 01
 * @sweep FFFF00 0 0 --set8 FFFF40 FF --set8 FFFF41 FF --set8 FFFF42 FF --set8 FFFF43 FF
 * @sweep FFFF00 0 0 --set8 FFFF40 80 --set8 FFFF41 01 --set8 FFFF42 02 --set8 FFFF43 03
 * @mutant s/0x2A6D365Au/0x2A6D365Bu/
 * @mutant s/= 41u/= 40u/
 * @mutant s/state + (state >> 16)/state ^ (state >> 16)/
 * @mutant s/(state \& 0xFFFFu)/0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    return sor1_random() == (ref->end.d[0] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x0104D8u, call, "sor1_random", 0u)
