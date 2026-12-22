/*
 * $009328 sor1_place_copy: the objects A0 and A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB812 45 --set8 FFB813 67 --set8 FFB814 89 --set8 FFB815 AB --set8 FFB816 CD --set8 FFB817 EF --set8 FFB818 11 --set8 FFB819 22 --set8 FFB81A 33 --set8 FFB81B 44 --setreg A0 FFFFB800 --setreg A1 FFFFD900
 * @mutant s/i <= 0x18u/i <= 0x14u/
 * @mutant s/i = 0x10u/i = 0x14u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_place_copy(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x009328u, call, "sor1_place_copy", 0u)
