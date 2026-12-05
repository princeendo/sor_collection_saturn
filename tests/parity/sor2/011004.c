/*
 * $011004 sor2_anim_with_facing: the object in A0, self in A2, the animation in
 * D0.W. The D0.W it leaves is compared, and work RAM.
 *
 * @every 1
 * @mutant s/(uint16_t)(anim + 1u)/(uint16_t)(anim + 2u)/
 * @mutant s/return (uint16_t)(anim \& 0xFFFEu);/return anim;/
 * @mutant s/OBJ_FACING) \& 0x01u) != 0u) anim/OBJ_FACING) \& 0x01u) == 0u) anim/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_anim_with_facing(in->a[0], in->a[2], (uint16_t)in->d[0]) == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x011004u, call, "sor2_anim_with_facing", 0u)
