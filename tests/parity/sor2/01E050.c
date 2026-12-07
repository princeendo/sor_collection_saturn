/*
 * $01E050 sor2_kind2c_flung_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @route 2p-ms-air
 * @from 110900
 * @every 1
 * @sweep FFFC22 0 0 --set8 49 FF --set8 52 01
 * @mutant s/OBJ_FLIGHT) - 1u)/OBJ_FLIGHT) - 2u)/
 * @mutant s/.clamped == 0u) return/.clamped != 0u) return/
 * @mutant s/sor2_thrown_hit_test(self);//
 * @mutant s/sor2_w8(self + OBJ_FLAGS_49, 0u);//
 * @mutant s/OBJ_SPEED_X = 0x2Au/OBJ_SPEED_X = 0x2Eu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_flung_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E050u, call, "sor2_kind2c_flung_state", 2u)
