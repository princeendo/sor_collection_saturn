/*
 * $0169F2 sor2_signal_hold: Signal in A2, from its state table
 * (the pass reads nothing it leaves); work RAM and the sound request are
 * compared.
 * The throw's sound request $020C reads the Z80 bus in the driver;
 * those captures replay and are compared since 2026-12-07. The sweeps
 * end the hold with nothing held, and throw (+$D0 at 1, holding the
 * player at $FFEF00, which is held).
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 D0 0 --set8 D1 1 --set8 49 0
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --or8 FFEF49 10
 * @mutant s/set_anim(self, 0x30u)/set_anim(self, 0x32u)/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);/sor2_w16(self + OBJ_MOVE, 1u);/
 * @mutant s/set_bit8(self + OBJ_FLAGS_49, 0x80u);/set_bit8(self + OBJ_FLAGS_49, 0x40u);/
 * @mutant /^void sor2_signal_hold/,/^}/s/set_bit8(self + OBJ_FLAGS_DE, 1u);/set_bit8(self + OBJ_FLAGS_DE, 2u);/
 * @mutant /^void sor2_signal_hold/,/^}/s/set_bit8(held + OBJ_FLAGS_48, 0x80u);/set_bit8(held + OBJ_FLAGS_48, 0x40u);/
 * @mutant /^void sor2_signal_hold/,/^}/s/sor2_w16(self + OBJ_STATE, 0x20u);/sor2_w16(self + OBJ_STATE, 0x22u);/
 * @mutant s/SOUND_THROW = 0x020Cu/SOUND_THROW = 0x020Du/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0169F2u, call, "sor2_signal_hold", 2u)
