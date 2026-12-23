/*
 * $018804 sor1_bonus_one: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 99 --set8 FFFF0A 99 --set8 FFFF0B 00
 * @mutant s/0xFFFF0Cu, 1u/0xFFFF0Cu, 2u/
 * @mutant s/0xFFFF0Cu, 1u/0xFFFF14u, 1u/
 * @mutant s/^    sor1_bonus_sound();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_one();
    return true;
}

SOR1_PARITY_ENTRY(0x018804u, call, "sor1_bonus_one", 0u)
