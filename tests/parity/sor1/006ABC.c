/*
 * $006ABC sor1_state_next_shown: the object A0, its animations A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --setreg A0 FFFFD900 --setreg A1 6CCE8
 * @sweep FFFF00 0 0 --set8 FFD901 00 --setreg A0 FFFFD900 --setreg A1 6D5D2
 * @sweep FFFF00 0 0 --set8 FFD901 3F --setreg A0 FFFFD900 --setreg A1 6CCE8
 * @sweep FFFF00 0 0 --set8 FFD901 3F --setreg A0 FFFFD900 --setreg A1 6D5D2
 * @mutant s/sor1_state_next_0(object, animations, 0u)/sor1_state_next_0(object, animations, 1u)/
 * @mutant s/^    sor1_state_next_0(object, animations, 0u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_next_shown(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x006ABCu, call, "sor1_state_next_shown", 0u)
