/*
 * $016DD6 sor2_kind18_walk_chain: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM and the sound requests are compared.
 * The cry (sound $0221) reads the Z80 bus; since 2026-12-07 those
 * captures replay and are compared. The sweeps take the cry (standing,
 * +$C0 at 0) and the state $16 hand-off (move kind 8 run out); the
 * stand-off's walk is checked through the captures. Still unchecked:
 * no capture or sweep reaches decide's close-target branch ($016F58:
 * move kind 8 with +$D0 from +$FC and +$FD), and no capture has the
 * player at the stand-off's distance $88 itself; their mutants (the
 * move value 8, + +$FC, the distance $88) are not rejected and are left
 * out. A sweep would have to place a player within $32 across and 7
 * deep of the enemy.
 *
 * @every 1
 * @from 52410
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 05 --set8 C0 00 --set8 C1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 08 --set8 D0 00 --set8 D1 00
 * @mutant s/t.dist > 0x00B8u/t.dist > 0x00A8u/
 * @mutant s/t->dy <= 6u/t->dy <= 5u/
 * @mutant s/walk_step(self, 0x0002u)/walk_step(self, 0x0004u)/
 * @mutant s/set_anim(self, 0x0038u);/set_anim(self, 0x0036u);/
 * @mutant s/EFFECT_BASE) >> 5)/EFFECT_BASE) >> 4)/
 * @mutant s/sor2_w16(self + OBJ_CRY, 0x0050u);/sor2_w16(self + OBJ_CRY, 0x0051u);/
 * @mutant s/sor2_sound_request(0x0221u);/sor2_sound_request(0x0222u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0016u);/sor2_w16(self + OBJ_STATE, 0x0018u);/
 * @mutant s/set_anim(self, 0x0032u);/set_anim(self, 0x0030u);/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D6, 0x000Cu);/sor2_w16(self + OBJ_MOVE_D6, 0x000Du);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind18_walk_chain(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x016DD6u, call, "sor2_kind18_walk_chain", 2u)
