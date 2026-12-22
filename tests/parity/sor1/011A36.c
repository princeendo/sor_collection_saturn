/*
 * $011A36 sor1_demo_time: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFB52 00 --set8 FFFB53 01
 * @sweep FFFF00 0 0 --set8 FFFF2A 01 --set8 FFFB52 00 --set8 FFFB53 01
 * @sweep FFFF00 0 0 --set8 FFFF2A 01 --set8 FFFB52 00 --set8 FFFB53 02
 * @mutant s/0xFFFB0Cu, 0x40u);$/0xFFFB0Cu, 0x41u);/
 * @mutant s/(sor1_r16(0xFFFB52u) - 1u)/(sor1_r16(0xFFFB52u) - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_demo_time();
    return true;
}

SOR1_PARITY_ENTRY(0x011A36u, call, "sor1_demo_time", 0u)
