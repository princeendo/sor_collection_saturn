/*
 * $004D40 sor1_shake_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFA44 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFFA44 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFA44 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @mutant s/0xFFFA1Au) != 0u || /0xFFFA1Au) == 0x7777u || /
 * @mutant s/ || sor1_r8(0xFFFA44u) != 0u//
 * @mutant s/0xFFFA44u, 1u/0xFFFA44u, 2u/
 * @mutant s/0xFFFA45u, 8u/0xFFFA45u, 7u/
 * @mutant s/0xA3u/0xA4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    (void)in;
    sor1_shake_start();
    return true;
}

SOR1_PARITY_ENTRY(0x004D40u, call, "sor1_shake_start", 0u)
