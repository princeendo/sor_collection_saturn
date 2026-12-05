/*
 * $010FC8 sor2_place_at_shadow: the object in A0, self in A2, the offsets in D0
 * and D1. Its callers read none of the registers it leaves (it changes
 * none); work RAM is compared.
 *
 * @every 1
 * @mutant s/OBJ_ANIM) \& 0xFFFEu)/OBJ_ANIM) \& 0xFFFFu)/
 * @mutant s/OBJ_FACING) \& 0x01u) == 0u) return;/OBJ_FACING) \& 0x02u) == 0u) return;/
 * @mutant s/0u - sor2_r32(obj + OBJ_OFFSET_X)/sor2_r32(obj + OBJ_OFFSET_X)/
 * @mutant s/sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_SHADOW_X));/sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_SHADOW_Y));/
 * @mutant s/sor2_w32(obj + OBJ_OFFSET_Y, dy);/sor2_w32(obj + OBJ_OFFSET_Y, dx);/
 * @mutant s/OBJ_ANIM) | 0x01u)/OBJ_ANIM) | 0x02u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_place_at_shadow(in->a[0], in->a[2], in->d[0], in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x010FC8u, call, "sor2_place_at_shadow", 0u)
