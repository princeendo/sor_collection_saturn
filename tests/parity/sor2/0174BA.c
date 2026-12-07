/*
 * $0174BA sor2_kind18_hop: the enemy in A2, from kind $18's state table
 * (the pass reads nothing it leaves); work RAM is compared.
 * No capture or sweep puts the strict target within 7 in depth at X
 * distances just inside $10 or $46, so those two bounds are checked only
 * coarsely (the mutants move each bound to the other).
 *
 * @from 64700
 * @every 1
 * @sweep 1E 0 0 --set8 1E 01
 * @sweep 20 -128 128 --step 2 --set8 1E 01 --max 48
 * @sweep 24 -12 12 --set8 1E 01 --max 64
 * @sweep 1E 0 0 --set8 1E 00 --set8 18 00 --set8 19 02 --set8 5E 00
 * @mutant s/t.dy <= 7u/t.dy <= 6u/
 * @mutant s/t.dx <= 0x46u/t.dx <= 0x10u/
 * @mutant s/t.dx > 0x10u/t.dx > 0x46u/
 * @mutant s/next_state(self, 0x3Au, 0x1Cu)/next_state(self, 0x3Au, 0x1Eu)/
 * @mutant s/GRAVITY = 0x5000u/GRAVITY = 0x4000u/
 * @mutant s/if ((height \& 0x80000000u) != 0u) return;/if ((height \& 0x80000000u) == 0u) return;/
 * @mutant s/sor2_w8(SHAKE, 0x1Fu)/sor2_w8(SHAKE, 0x1Eu)/
 * @mutant s/OBJ_FRAME) != 2u/OBJ_FRAME) != 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind18_hop(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0174BAu, call, "sor2_kind18_hop", 2u)
