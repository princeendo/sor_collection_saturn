/*
 * $01FCFC sor2_kind32_holding: the enemy in A2, from kind $32's state
 * table (the pass reads nothing it leaves); work RAM is compared.
 * The throw requests sound $021D, which takes the Z80 bus in the driver:
 * those captures do not replay (@unreplayable), so the throw (the count
 * reaching 0) has no check here; none of the route's captures throws.
 *
 * @route 1p-brawl
 * @from 155310
 * @every 1
 * @unreplayable
 * @sweep 48 0 0 --set8 49 00
 * @sweep 48 0 0 --set8 49 10
 * @mutant s/(sor2_r16(self + OBJ_D0) - 1u)/(sor2_r16(self + OBJ_D0) - 2u)/
 * @mutant s/| 0x80u) \& ~0x30u)/| 0x80u) \& ~0x20u)/
 * @mutant s/OBJ_FLAGS_49) \& 0x10u) == 0u)/OBJ_FLAGS_49) \& 0x20u) == 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_holding(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FCFCu, call, "sor2_kind32_holding", 2u)
