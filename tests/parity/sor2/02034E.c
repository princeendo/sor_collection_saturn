/*
 * $02034E sor2_kind32_lifted_state: kind $32 in A2, from its state
 * table (the pass reads no register it leaves); work RAM is compared.
 * No M2.2a route runs it: 1p-kind32-idle-vault idles in Stage 8, so a
 * kind $32's hold ($0202D8) runs to its end and it lifts the player. The
 * sweep sets the animation's end (+$1E bit 0) with self's facing as it is
 * and turned (+$0E + 1), for both X tables.
 *
 * @route 1p-kind32-idle-vault
 * @from 169600
 * @every 1
 * @sweep 0E 0 1 --or8 1E 01 --max 64
 * @mutant s/LIFT_ANIM = 0x0008u/LIFT_ANIM = 0x000Au/
 * @mutant s/LIFT_STATE = 0x001Au/LIFT_STATE = 0x0018u/
 * @mutant s/PLACE_SAME = 0x005692u/PLACE_SAME = 0x00561Au/
 * @mutant s/PLACE_OTHER = 0x00561Au/PLACE_OTHER = 0x005692u/
 * @mutant s/LIFT_WAIT = 0x0014u/LIFT_WAIT = 0x0015u/
 * @mutant s/OBJ_FLAGS_49) ^ 0x01u/OBJ_FLAGS_49) ^ 0x02u/
 * @mutant s/(uint16_t)sor2_r8(self + OBJ_WAIT_FE)/0u/
 * @mutant s/sor2_w32(self + OBJ_OFFSET_X, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_lifted_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x02034Eu, call, "sor2_kind32_lifted_state", 2u)
