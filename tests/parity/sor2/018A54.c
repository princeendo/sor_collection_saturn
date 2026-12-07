/*
 * $018A54 sor2_kind1a_hop_state: the enemy in A2. The dispatcher reads no register it leaves;
 * work RAM and the sound request are compared. The pounce frames (sound
 * $021F reads the Z80 bus) replay and are compared since 2026-12-07, so
 * the pounce itself has mutants, and so do its tests: the route's
 * flights are $12 or more from the players in depth, so the sweeps move
 * the enemy to
 * their depth (dY 0) or 8 from it, across X, and one puts it in state
 * $20, which never looks for a player.
 *
 * @every 1
 * @from 21600
 * @sweep 20 20 60 --poke 24 -18
 * @sweep 20 20 60 --poke 24 -10
 * @sweep FFFC22 0 0 --set8 0 00 --set8 1 20
 * @mutant s/frame == 3u/frame == 4u/
 * @mutant s/t.dx <= 0x0046u/t.dx <= 0x0047u/
 * @mutant s/t.dy <= 0x0007u/t.dy <= 0x0008u/
 * @mutant s/0xFFFA8000u/0xFFFA0000u/
 * @mutant s/!= STATE_POUNCE/!= 0x0022u/
 * @mutant s/sor2_w16(self + OBJ_ANIM_TIME, 0x0001u);//
 * @mutant s/set_anim(self, 0x0038u);/set_anim(self, 0x0036u);/
 * @mutant s/STATE_POUNCE = 0x20u/STATE_POUNCE = 0x22u/
 * @mutant s/sor2_sound_request(0x021Fu);/sor2_sound_request(0x0220u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind1a_hop_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x018A54u, call, "sor2_kind1a_hop_state", 2u)
