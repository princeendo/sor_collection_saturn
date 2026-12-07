/*
 * $01F2C4 sor2_debris_step_heavy: the record in A2, the slot in A1. Its caller reads no
 * register it leaves; work RAM is compared.
 *
 * @every 1
 * @from 126500
 * @sweep 18 -24 0 --step 1
 * @mutant s/0x00005000u); }/0x00004000u); }/
 * @mutant s/(FRAME_COUNT) \& 0x01u) == 0u/(FRAME_COUNT) \& 0x01u) != 0u/
 * @mutant s/>> 1));/>> 2));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_debris_step_heavy(in->a[2], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F2C4u, call, "sor2_debris_step_heavy", 2u)
