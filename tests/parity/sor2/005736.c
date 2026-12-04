/*
 * $005736 sor2_free_slot: the slot number in D0.B. Its only caller,
 * $00570A, reads the slot in A0; that is compared.
 *
 * @every 1
 * @mutant s/<< 5)/<< 4)/
 * @mutant s/SLOT_BASE = 0xFFFFFA00u/SLOT_BASE = 0xFFFFFA20u/
 * @mutant s/sor2_w8(slot + SLOT_1E, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_free_slot((uint8_t)in->d[0]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x005736u, call, "sor2_free_slot", 0u)
