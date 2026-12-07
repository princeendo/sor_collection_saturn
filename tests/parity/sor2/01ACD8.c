/*
 * $01ACD8 sor2_kind22_hold_item: the item in A0, the enemy in A2. Its callers read A0, which
 * it keeps; work RAM is compared.
 *
 * @every 1
 * @from 33400
 * @mutant s/sor2_w8(obj + OBJ_FLAGS_49, 0x80u);/sor2_w8(obj + OBJ_FLAGS_49, 0x00u);/
 * @mutant s/sor2_w16(obj + OBJ_TIMER_72, 0x0003u);/sor2_w16(obj + OBJ_TIMER_72, 0x0002u);/
 * @mutant s/sor2_w16(obj + OBJ_BOX_66, 0x0008u);/sor2_w16(obj + OBJ_BOX_66, 0x0018u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_hold_item(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01ACD8u, call, "sor2_kind22_hold_item", 2u)
