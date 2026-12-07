/*
 * $01F160 sor2_kind30_throw_setup: the new object in A0, the thrower in
 * A2, the offsets in D0 and D1 and the animation in D5.W. Its caller
 * ($01F14C) reads no register it leaves; work RAM is compared.
 *
 * @from 126590
 * @every 1
 * @sweep 0E 0 0 --or8 0F 01
 * @sweep 5E -3 3
 * @mutant s/sor2_w16(obj + OBJ_KIND, 0x30u)/sor2_w16(obj + OBJ_KIND, 0x32u)/
 * @mutant s/dy + sor2_r32(self + OBJ_OFFSET_Y)/dy/
 * @mutant s/OBJ_STATE, 0x2Cu)/OBJ_STATE, 0x2Eu)/
 * @mutant s/OBJ_66 + 4u, 4u)/OBJ_66 + 4u, 5u)/
 * @mutant s/OBJ_28, 0x10u)/OBJ_28, 0x11u)/
 * @mutant s/sor2_w32(obj + OBJ_SPEED_2A, 0u - sor2_r32(obj + OBJ_SPEED_2A));//
 * @mutant s/sor2_w32(obj + OBJ_OFFSET_X, 0u);//
 * @mutant s/OBJ_52, 0x28u)/OBJ_52, 0x29u)/
 * @mutant s/sor2_w8(obj + OBJ_1E, 0x1Cu)/sor2_w8(obj + OBJ_1E, 0x1Du)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_throw_setup(in->a[0], in->a[2], in->d[0], in->d[1], (uint16_t)in->d[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F160u, call, "sor2_kind30_throw_setup", 2u)
