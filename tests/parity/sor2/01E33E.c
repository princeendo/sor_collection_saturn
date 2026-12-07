/*
 * $01E33E sor2_chain_hit_probe: the object in A2, its chain slot in A0.
 * Its callers read A0, which it gives back unchanged, and no other
 * register. Freeing the probe again clears what $010F6C already cleared
 * (state, +$49, +$1E), so no mutant there can be told apart.
 *
 * @from 110500
 * @every 1
 * @mutant s/PROBE_DAMAGE = 0x14u/PROBE_DAMAGE = 0x18u/
 * @mutant s/PROBE_HALF = 8u/PROBE_HALF = 4u/
 * @mutant s/PROBE_HIT_6C = 0x0703u/PROBE_HIT_6C = 0x0704u/
 * @mutant s/sor2_w32(probe + OBJ_HEIGHT, sy - y);/sor2_w32(probe + OBJ_HEIGHT, y - sy);/
 * @mutant s/sor2_w16(probe + OBJ_ANIM, sor2_r16(self + OBJ_ANIM));//
 * @mutant s/SOUND_PROBE_HIT = 0x0441u/SOUND_PROBE_HIT = 0x0442u/
 * @mutant s/== 0u) dx = (uint16_t)(0u - dx)/!= 0u) dx = (uint16_t)(0u - dx)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_chain_hit_probe(in->a[2], in->a[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E33Eu, call, "sor2_chain_hit_probe", 2u)
