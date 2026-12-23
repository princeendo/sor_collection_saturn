/*
 * $010454 sor1_copy128: from A1 to A2. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD800 01 --set8 FFD801 12 --set8 FFD802 23 --set8 FFD803 34 --set8 FFD804 45 --set8 FFD805 56 --set8 FFD806 67 --set8 FFD807 78 --set8 FFD808 89 --set8 FFD809 9A --set8 FFD80A AB --set8 FFD80B BC --set8 FFD80C CD --set8 FFD80D DE --set8 FFD80E EF --set8 FFD80F 00 --set8 FFD810 11 --set8 FFD811 22 --set8 FFD812 33 --set8 FFD813 44 --set8 FFD814 55 --set8 FFD815 66 --set8 FFD816 77 --set8 FFD817 88 --set8 FFD818 99 --set8 FFD819 AA --set8 FFD81A BB --set8 FFD81B CC --setreg A1 FFFFD800 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0  --setreg A1 1A68E --setreg A2 FFFFD900
 * @mutant s/sor1_copy16(from, to)/sor1_copy16(from + 2u, to)/
 * @mutant s/from + 16u, to + 16u/from + 16u, to + 20u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_copy128(in->a[1], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x010454u, call, "sor1_copy128", 0u)
