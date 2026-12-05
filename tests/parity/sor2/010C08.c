/*
 * $010C08 $sor2_item_scroll_off: the object in A2. Its caller $010AF0 reads no register it
 * leaves; work RAM is compared.
 *
 * @every 8
 * @sweep 20 -400 0 --step 4
 * @mutant s/< -0x10) leave_play/< -0x20) leave_play/
 * @mutant s/if ((int16_t)x < -0x10) leave_play(self);/if ((int16_t)x < -0x10) sor2_w16(self + OBJ_STATE, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_scroll_off(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010C08u, call, "sor2_item_scroll_off", 2u)
