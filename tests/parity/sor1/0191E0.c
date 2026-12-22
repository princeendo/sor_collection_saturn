/*
 * $0191E0 sor1_ripple_step: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB32 00 --set8 FFFB33 10 --set8 FFFB34 00 --set8 FFFB35 01 --set8 FFFC18 00 --set8 FFFC19 01 --set8 FFFC1A 23 --set8 FFFC1B 45 --set8 FFFC1C 00 --set8 FFFC1D 0A --set8 FFFC1E 56 --set8 FFFC1F 78 --set8 FFE002 01 --set8 FFE003 23 --set8 FF5104 80 --set8 FF5105 01 --set8 FF5110 01 --set8 FF5111 23 --set8 FF511C FF --set8 FF511D 01 --set8 FF5120 80 --set8 FF5121 00 --set8 FF5124 7F --set8 FF5125 FF --set8 FF517C 12 --set8 FF517D 34
 * @sweep FFFF00 0 0 --set8 FFFB32 00 --set8 FFFB33 10 --set8 FFFB34 00 --set8 FFFB35 02 --set8 FFFC18 00 --set8 FFFC19 01 --set8 FFFC1A 23 --set8 FFFC1B 45 --set8 FFFC1C 00 --set8 FFFC1D 0A --set8 FFFC1E 56 --set8 FFFC1F 78 --set8 FFE002 80 --set8 FFE003 03 --set8 FF5104 80 --set8 FF5105 01 --set8 FF5110 01 --set8 FF5111 23 --set8 FF511C FF --set8 FF511D 01 --set8 FF5120 80 --set8 FF5121 00 --set8 FF5124 7F --set8 FF5125 FF --set8 FF517C 12 --set8 FF517D 34
 * @sweep FFFF00 0 0 --set8 FFFB32 00 --set8 FFFB33 10 --set8 FFFB34 00 --set8 FFFB35 01 --set8 FFFC18 00 --set8 FFFC19 01 --set8 FFFC1A 23 --set8 FFFC1B 45 --set8 FFFC1C 00 --set8 FFFC1D 0A --set8 FFFC1E 56 --set8 FFFC1F 78 --set8 FFE002 FF --set8 FFE003 01 --set8 FF5104 80 --set8 FF5105 01 --set8 FF5110 01 --set8 FF5111 23 --set8 FF511C FF --set8 FF511D 01 --set8 FF5120 80 --set8 FF5121 00 --set8 FF5124 7F --set8 FF5125 FF --set8 FF517C 12 --set8 FF517D 34
 * @mutant s/turn != 0u ? turn/turn != 1u ? turn/
 * @mutant s/if (turn == 0u) sor1_w32(0xFFFC18u, 0u - /if (turn == 0u) sor1_w32(0xFFFC18u, /
 * @mutant s/i < 0x7Cu; i += 4u) sor1_w32(0xFF5000u/i < 0x78u; i += 4u) sor1_w32(0xFF5000u/
 * @mutant s/i < 0x7Cu; i += 4u) sor1_w32(0xFF5100u/i < 0x78u; i += 4u) sor1_w32(0xFF5100u/
 * @mutant s/0xFF517Cu, next/0xFF517Cu, 0u/
 * @mutant s/i < 98u/i < 97u/
 * @mutant s/i < 32u/i < 31u/
 * @mutant s/i < 8u ? half/i < 7u ? half/
 * @mutant s/i < 256u/i < 255u/
 * @mutant s/i \* 2u, flat/i * 2u, slow/
 * @mutant s/ | (v \& 0x8000u)//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ripple_step();
    return true;
}

SOR1_PARITY_ENTRY(0x0191E0u, call, "sor1_ripple_step", 0u)
