/*
 * $010F3E sor2_kind44_off_screen: the enemy in A2. Its callers read C alone (compared).
 *
 * @every 1
 * @from 110200
 * @sweep 20 -400 400 --step 8
 * @mutant s/x < -0x18/x < -0x17/
 * @mutant s/x > 0x0158/x > 0x0159/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind44_off_screen(in->a[2]) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x010F3Eu, call, "sor2_kind44_off_screen", 2u)
