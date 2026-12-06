/*
 * $015682 sor2_barbon_hold: Barbon in A2 (state $1A), from his state
 * table; the pass reads no register it leaves; work RAM is compared. His
 * throw requests the sound $0233, which takes the Z80 bus in the driver:
 * those replays do not finish (@unreplayable; 7 of the route's 98), so
 * the throw's own writes (+$DE bit 0, the held object's bits, state $20)
 * have no check here: a sweep forcing the throw replays nothing. The
 * native run checks them (Barbon throws on the route without the held
 * life). Sweeps: the count +$D0 at 1 with his +$49 bit 5 clear (the hold
 * over, $015700).
 *
 * @every 1
 * @nohold-every 1
 * @unreplayable
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 01 --set8 49 80
 * @mutant s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant s/(uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u)/(uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 2u)/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);/sor2_w16(self + OBJ_MOVE, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015682u, call, "sor2_barbon_hold", 2u)
