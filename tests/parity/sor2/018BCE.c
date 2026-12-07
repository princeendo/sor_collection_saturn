/*
 * $018BCE sor2_kind1a_lunge_check: the enemy in A2, from kind $1A's state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @from 21400
 * @every 9
 * @sweep 20 -256 256 --step 16 --max 64
 * @mutant s/t.dx > NEAR_X/t.dx >= NEAR_X - 8u/
 * @mutant s/(screen_x \& 0x8000u) == 0u/(screen_x \& 0x8000u) != 0u/
 * @mutant s/OBJ_STATE, 0x1Eu)/OBJ_STATE, 0x1Cu)/
 * @mutant s/face | 0x1Cu/face | 0x1Eu/
 * @mutant s/\& ~0x80u/\& ~0x00u/
 * @mutant s/(t.dirs \& 1u)/(t.dirs \& 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind1a_lunge_check(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x018BCEu, call, "sor2_kind1a_lunge_check", 2u)
