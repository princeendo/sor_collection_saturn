/*
 * $016C24 sor1_boss_copy_step: the object A0. No result.
 *
 * @sweep FFFF00 0 0  --set8 78 01 --set8 0 99 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0  --set8 78 02 --set8 0 99 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0  --set8 78 00 --set8 0 99 --setreg A0 FFFFD900
 * @mutant s/copy + 0x78u) - 1u/copy + 0x78u) - 2u/
 * @mutant s/left == 0u) sor1/left == 1u) sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_copy_step(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x016C24u, call, "sor1_boss_copy_step", 0u)
