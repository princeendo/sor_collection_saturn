/*
 * $0048E6 sor2_attack_box: the object in A2, the caller's D3.B. Its
 * callers ($004CC0, $004FB4) test D1.W | D2.W and, when nonzero, read
 * D7.W; those are compared.
 *
 * @every 199
 * @sweep 0E 0 1
 * @sweep 18 -2 2
 * @mutant s/box\[3\] < 0x20u/box[3] < 0x18u/
 * @mutant s/0x0400u | box\[3\]/0x0200u | box[3]/
 * @mutant s/sext8(box\[0\]) \* 2u/sext8(box[0])/
 * @mutant s/OBJ_FRAME) \* 4u/OBJ_FRAME) * 2u/
 * @mutant s/z = box\[2\];/z = box[1];/
 * @mutant s/uint8_t z = d3;/uint8_t z = (uint8_t)(d3 ^ 1u);/
 * @mutant s/\& 0xFFFEu)/\& 0xFFFFu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_attack_t r = sor2_attack_box(in->a[2], (uint8_t)in->d[3]);
    if (r.reach_x != (uint16_t)ref->end.d[1] || r.reach_y != (uint16_t)ref->end.d[2]) return false;
    return (r.reach_x | r.reach_y) == 0u || r.hit_sound == (uint16_t)ref->end.d[7];
}

SOR2_PARITY_ENTRY(0x0048E6u, call, "sor2_attack_box", 2u)
