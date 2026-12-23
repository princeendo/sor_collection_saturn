/*
 * $01048C sor1_copy16: from A1 to A2. The addresses after are not compared.
 *
 * @sweep FFFF00 0 0 --setreg A2 FFFF9000 --set8 FF900C 5A --set8 FF900D A5 --set8 FF900E 5A --set8 FF900F A5
 * @mutant s/i < 16u/i < 12u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_copy16(in->a[1], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x01048Cu, call, "sor1_copy16", 0u)
