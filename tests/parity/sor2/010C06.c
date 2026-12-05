/*
 * $010C06 $sor2_item_idle: the object in A2. Its caller $010AF0 reads no register it
 * leaves; work RAM is compared.
 *
 * @every 4
 * @mutant s/void sor2_item_idle(uint32_t self) { (void)self; }/void sor2_item_idle(uint32_t self) { sor2_w8(self + 0x1Eu, 0u); }/
 * @mutant s/void sor2_item_idle(uint32_t self) { (void)self; }/void sor2_item_idle(uint32_t self) { sor2_w16(self, 0u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_idle(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010C06u, call, "sor2_item_idle", 2u)
