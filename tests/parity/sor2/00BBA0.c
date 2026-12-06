/*
 * $00BBA0 sor2_player_knocked_out: the player in A2 (state 6), from the
 * player dispatchers, which read no register it leaves; work RAM is
 * compared. Its knock-out sound is a $02xx request, which takes the Z80
 * bus in the driver: those captures do not replay (@unreplayable).
 * Sweeps: the wait +$4A; the first fall on the ground with the knock-back
 * speed +$92 over a range; still falling (height above). Lying down
 * (+$48 bit 2, height 0) makes the kind's knock-out sound ($00BC78), a
 * $02xx request: no replay finishes it, so that path has no check here,
 * and the mutants of its count +$3A, its height test and its sound table
 * are left out.
 *
 * @every 1
 * @nohold-every 4
 * @unreplayable
 * @sweep 4A 0 0 --set8 4A 02
 * @sweep 92 -64 64 --step 32 --set8 4A 00 --set8 48 00 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --set8 30 00 --set8 31 00
 * @sweep 5E -2 -1 --set8 4A 00 --or8 48 04 --set8 5E 00 --set8 5F 00
 * @mutant s/sor2_w8(self + OBJ_4A, (uint8_t)(wait - 1u));/sor2_w8(self + OBJ_4A, (uint8_t)(wait - 2u));/
 * @mutant s/set_anim(self, 0x16u);/set_anim(self, 0x14u);/
 * @mutant s/0xFFFE4000u/0xFFFE8000u/
 * @mutant s/(int16_t)sor2_r16(self + OBJ_92) >> 1/(int16_t)sor2_r16(self + OBJ_92) >> 2/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_knocked_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00BBA0u, call, "sor2_player_knocked_out", 2u)
