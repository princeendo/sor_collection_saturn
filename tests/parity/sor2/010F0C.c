/*
 * $010F0C sor2_move_by_speed: $010F0C: the object in A2. Its D0 result
 * is returned; work RAM is what this harness compares.
 *
 * @every 750
 * @mutant s/0x24u, 0x44u, 0x5Eu, 0x06u/0x24u, 0x44u, 0x5Au, 0x06u/
 * @mutant s/sor2_w32(obj + push_at, 0u);/sor2_w32(obj + push_at, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor2_move_by_speed(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010F0Cu, call, "sor2_move_by_speed", 2u)
