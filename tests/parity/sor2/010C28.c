/*
 * $010C28 sor2_item_on_ground: the item in A2. Its caller $010AF0 reads none of
 * the registers it leaves; work RAM is compared.
 *
 * Every kind's sound request in the table at $010C76 is $042E, so the
 * table's offset has no mutant.
 *
 * @every 148
 * @sweep 20 -640 0 --step 8
 * @sweep FFFC22 0 0 --or8 49 04
 * @sweep FFFC22 0 0 --or8 49 05
 * @mutant s/< -0x20/< -0x1F/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0u);//
 * @mutant s/sor2_w8(self + OBJ_VISIBLE, 0u);//
 * @mutant s/(flags \& 0x04u) == 0u) return/(flags \& 0x08u) == 0u) return/
 * @mutant s/sor2_w16(self + OBJ_STATE, 4u)/sor2_w16(self + OBJ_STATE, 5u)/
 * @mutant s/OBJ_TIMER_72, 0x28u/OBJ_TIMER_72, 0x29u/
 * @mutant s/0xFFFE0000u/0xFFFF0000u/
 * @mutant s/0u - sor2_r32(self + OBJ_SPEED_X)/sor2_r32(self + OBJ_SPEED_X)/
 * @mutant s/\& ~0x80u/\& ~0x40u/
 * @mutant s/\& ~0x40u));$/\& ~0x20u));/
 * @mutant s/\& 0x01u) | 0x02u)/\& 0x01u) | 0x04u)/
 * @mutant s/sor2_w32(self + OBJ_FROM_X, sor2_r32(self + OBJ_SHADOW_X));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_on_ground(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010C28u, call, "sor2_item_on_ground", 2u)
