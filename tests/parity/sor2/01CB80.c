/*
 * $01CB80 sor2_kind14_walk_in: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM and the sound requests are compared. The
 * sweep moves +$20 so that both screen-X edges and the clamped area move
 * (split and leap, $01CD36) run.
 *
 * @every 1
 * @from 16090
 * @sweep 20 -640 640 --step 8
 * @mutant s/0x00060000u);/0x00050000u);/
 * @mutant s/x < -0x58 ||/x < -0x48 ||/
 * @mutant s/x > 0x0198) return;/x > 0x0188) return;/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x002Au);/sor2_w16(self + OBJ_STATE, 0x002Cu);/
 * @mutant s/if (sor2_move_in_area(self).clamped != 0u) { split_and_leap(self); return; }/(void)sor2_move_in_area(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_walk_in(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CB80u, call, "sor2_kind14_walk_in", 2u)
