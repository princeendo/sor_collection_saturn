/*
 * $013EBC sor1_strength_13ebc: the enemy A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900
 * @mutant s/0x33u, row\[0\]/0x33u, row[1]/
 * @mutant s/0x34u, row\[1\]/0x34u, row[0]/
 * @mutant s/0xFFFFC6u) \* 2u/0xFFFFC6u) * 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_strength_13ebc(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x013EBCu, call, "sor1_strength_13ebc", 0u)
