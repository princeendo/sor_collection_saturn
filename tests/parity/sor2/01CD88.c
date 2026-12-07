/*
 * $01CD88 sor2_kind14_throw_off: the enemy in A2, the dispatcher's D3.B.
 * The dispatcher reads no register it leaves; work RAM and the sound
 * requests are compared. The throw (sounds $0220, $043D) and the split
 * ($01CD36, sound $0214) take the Z80 bus: no replay finishes them, so
 * only the frames before them (attack, move) and the screen range's
 * outer edges are checked here. The throw's object set-up is unchecked.
 *
 * @every 1
 * @unreplayable
 * @from 20170
 * @mutant s/x < 0x0008 || x > 0x0138/x < -0x0010 || x > 0x0138/
 * @mutant s/x < 0x0008 || x > 0x0138/x < 0x0008 || x > 0x0158/
 * @mutant s/faces_left(self) ? v : 0u - v/v/
 * @mutant s/    sor2_twin_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_throw_off(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CD88u, call, "sor2_kind14_throw_off", 2u)
