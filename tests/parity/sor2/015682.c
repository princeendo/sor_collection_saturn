/*
 * $015682 sor2_barbon_hold: Barbon in A2 (state $1A), from his state
 * table; the pass reads no register it leaves; work RAM is compared. His
 * throw requests the sound $0233, which reads the Z80 bus in the driver;
 * those captures (7 of the route's 98) replay and are compared since
 * 2026-12-07, with the throw's own writes (+$DE bit 0, the held object's
 * bits, state $20). Sweeps: the count +$D0 at 1 with his +$49 bit 5
 * clear (the hold over, $015700); the throw (+$D0 at 1, holding the
 * player at $FFEF00, which is held).
 *
 * @every 1
 * @nohold-every 1
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 01 --set8 49 80
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --or8 FFEF49 10
 * @mutant s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant s/(uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u)/(uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 2u)/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);/sor2_w16(self + OBJ_MOVE, 1u);/
 * @mutant /^void sor2_barbon_hold/,/^}/s/set_bit8(self + OBJ_FLAGS_DE, 0x01u);/set_bit8(self + OBJ_FLAGS_DE, 0x02u);/
 * @mutant /^void sor2_barbon_hold/,/^}/s/set_bit8(held + OBJ_FLAGS_48, 0x80u);/set_bit8(held + OBJ_FLAGS_48, 0x40u);/
 * @mutant /^void sor2_barbon_hold/,/^}/s/sor2_w16(self + OBJ_STATE, 0x20u);/sor2_w16(self + OBJ_STATE, 0x22u);/
 * @mutant /^void sor2_barbon_hold/,/^}/s/take_bit8(held + OBJ_FLAGS_49, 0x10u)/take_bit8(held + OBJ_FLAGS_49, 0x08u)/
 * @mutant s/SOUND_THROW = 0x0233u/SOUND_THROW = 0x0234u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015682u, call, "sor2_barbon_hold", 2u)
