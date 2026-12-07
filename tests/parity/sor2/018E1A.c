/*
 * $018E1A sor2_part_step: the object in A2. Its callers pass D0, D1, D3.W
 * and D7 to $018C44 (all compared); work RAM is compared.
 *
 * @every 1
 * @from 17000
 * @mutant s/0x000Fu/0x000Eu/
 * @mutant s/(step << 2)/(step << 1)/
 * @mutant s/sor2_be16(p + 2) << 16)/sor2_be16(p) << 16)/
 * @mutant s/r.height = sor2_r32(self + OBJ_HEIGHT);/r.height = sor2_r32(self + OBJ_SHADOW_Y);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    const sor2_part_step_t r = sor2_part_step(in->a[2]);
    return r.x == ref->end.d[0] && r.y == ref->end.d[1] && r.height == ref->end.d[7] &&
           r.step == (uint16_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x018E1Au, call, "sor2_part_step", 2u)
