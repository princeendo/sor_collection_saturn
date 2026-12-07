/*
 * $01DD7E sor2_kind2c_go_off_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @from 111700
 * @every 1
 * @sweep FFFC22 0 0 --set8 81 05
 * @mutant s/PARTS_STATE = 0x08u/PARTS_STATE = 0x0Au/
 * @mutant s/(de \& 0x04u) != 0u/(de \& 0x04u) == 0u/
 * @mutant s/sor2_w16(self + OBJ_LIFE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_go_off_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01DD7Eu, call, "sor2_kind2c_go_off_state", 2u)
