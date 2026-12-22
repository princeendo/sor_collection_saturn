/*
 * $0067F8 sor1_state_next_cf: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFD901 01 --setreg A0 FFFFD900
 * @mutant s/0xCFu/0xCEu/
 * @mutant s/0x0Du, 0x0Cu/0x0Du, 0x0Bu/
 * @mutant s/0xFEu/0xFFu/
 * @mutant s/0x30u) + 1u/0x30u) + 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_next_cf(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0067F8u, call, "sor1_state_next_cf", 0u)
