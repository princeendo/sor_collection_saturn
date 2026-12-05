/*
 * $010E2E $sor2_item_fall: the object in A2. Its caller $010AF0 reads no register it
 * leaves; work RAM is compared.
 *
 * @every 1
 * @mutant s/(vz2 \& 0x80000000u) != 0u ||/(vz2 \& 0x80000000u) == 0u ||/
 * @mutant s/sor2_w16(self + OBJ_STATE, 8u);/sor2_w16(self + OBJ_STATE, 6u);/
 * @mutant s/^    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_72) - 1u);$/    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_72) - 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_fall(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010E2Eu, call, "sor2_item_fall", 2u)
