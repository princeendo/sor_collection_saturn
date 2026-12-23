/*
 * $010C88 sor1_time_step: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA79 00 --set8 FFFA1A 00 --set8 FFFB58 00 --set8 FFFB59 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFFB01 50 --set8 FFFB02 77
 * @sweep FFFF00 0 0 --set8 FFFA79 01 --set8 FFFA1A 00 --set8 FFFB58 00 --set8 FFFB59 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFFB01 50 --set8 FFFB02 77
 * @sweep FFFF00 0 0 --set8 FFFA79 00 --set8 FFFA1A 01 --set8 FFFB58 00 --set8 FFFB59 01 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFFB01 50 --set8 FFFB02 77
 * @sweep FFFF00 0 0 --set8 FFFA79 00 --set8 FFFA1A 00 --set8 FFFB58 00 --set8 FFFB59 02 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFFB01 50 --set8 FFFB02 77
 * @sweep FFFF00 0 0 --set8 FFFA79 00 --set8 FFFA1A 00 --set8 FFFB58 00 --set8 FFFB59 01 --set8 FFFF18 01 --set8 FFB800 02 --set8 FFFB01 50 --set8 FFFB02 77
 * @mutant s/0xFFFA79u) != 0u ||/0xFFFA79u) == 0xAAu ||/
 * @mutant s/ || sor1_r8(0xFFFA1Au) != 0u/ /
 * @mutant s/0xFFFB58u) - 1u/0xFFFB58u) - 2u/
 * @mutant s/0xFFFB58u, 90u/0xFFFB58u, 91u/
 * @mutant s/if (sor1_players_in()) //
 * @mutant s/sor1_time_add(12u)/sor1_time_add(11u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_time_step();
    return true;
}

SOR1_PARITY_ENTRY(0x010C88u, call, "sor1_time_step", 0u)
