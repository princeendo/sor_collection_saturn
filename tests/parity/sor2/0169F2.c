/*
 * $0169F2 sor2_signal_hold: Signal in A2, from its state table
 * (the pass reads nothing it leaves); work RAM and the sound request are
 * compared.
 * The throw's sound request $020C takes the Z80 bus in the driver:
 * those captures do not replay (@unreplayable).
 * So the throw itself (state $20, the held player's bits) has no
 * mutant; the sweep ends the hold with nothing held.
 *
 * @every 1
 * @unreplayable
 * @sweep FFFC22 0 0 --set8 D0 0 --set8 D1 1 --set8 49 0
 * @mutant s/set_anim(self, 0x30u)/set_anim(self, 0x32u)/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);/sor2_w16(self + OBJ_MOVE, 1u);/
 * @mutant s/set_bit8(self + OBJ_FLAGS_49, 0x80u);/set_bit8(self + OBJ_FLAGS_49, 0x40u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0169F2u, call, "sor2_signal_hold", 2u)
