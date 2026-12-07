/*
 * $01BBD0 sor2_kind22_thrown: the object in A2. Its caller, the item pass,
 * reads no register it leaves; work RAM is compared.
 *
 * @from 98840
 * @every 1
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x28u);/sor2_w16(self + OBJ_STATE, 0x2Au);/
 * @mutant s/sor2_w16(self + OBJ_72, 0x14u);/sor2_w16(self + OBJ_72, 0x15u);/
 * @mutant s/sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_thrown(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BBD0u, call, "sor2_kind22_thrown", 2u)
