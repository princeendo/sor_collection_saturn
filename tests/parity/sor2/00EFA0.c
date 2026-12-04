/*
 * $00EFA0 sor2_enemy_walk_step: $00EFA0: the enemy in A2, its walking
 * animation in D3.W; returns what $00EDDC returns (D5.B, D3.B),
 * compared as there.
 *
 * @every 60
 * @sweep D2 -8 8
 * @sweep D6 -64 64 --step 4
 * @sweep D2 -8 8 --or8 0F 01
 * @sweep 20 -4096 4096 --step 64
 * @sweep 24 -512 512 --step 8
 * @sweep 20 -4096 4096 --step 64 --or8 0F 01 --set8 D2 00 --set8 D3 06
 * @mutant s/? (dx \& 0x80000000u) == 0u :/? (dx \& 0x80000000u) != 0u :/
 * @mutant s/<< 16) >> 4)/<< 16) >> 3)/
 * @mutant s/sor2_w16(self + OBJ_WALKED, 0u);/sor2_w16(self + OBJ_WALKED, 1u);/
 * @mutant s/r.clamped != 0u ||/0 ||/
 * @mutant s/signs\[0\], step)/signs[1], step)/
 * @mutant s/(sor2_r16(self + OBJ_DIR) \& 7u)/(sor2_r16(self + OBJ_DIR) \& 3u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_area_t r = sor2_enemy_walk_step(in->a[2], (uint16_t)in->d[3]);
    return r.clamped == (uint8_t)ref->end.d[5] && r.on_edge == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x00EFA0u, call, "sor2_enemy_walk_step", 2u)
