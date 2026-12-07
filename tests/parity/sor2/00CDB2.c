/*
 * $00CDB2 sor2_hold_jump_state: the player in A2, its buttons in D7.W and
 * the dispatcher's D3.B (for $004CBE), from the player state tables (the
 * dispatcher reads nothing it leaves); work RAM is compared.
 * Hits from the slam may request a $02xx sound, which takes the Z80 bus
 * in the driver; those captures replay like the rest, so the slam's
 * shake, sound and hit test have mutants.
 *
 * @route 2p-ms-air
 * @from 3340
 * @every 3
 * @sweep FFFC22 0 0 --setreg D7 10
 * @sweep FFFC22 0 0 --setreg D7 0808
 * @sweep 4A 0 0 --set8 4B 08
 * @sweep 4A 0 0 --set8 4B 04
 * @sweep 3A 0 0 --set8 3A 00 --set8 3B 05 --setreg D7 0C04
 * @sweep 3A 0 0 --set8 3A FF --set8 3B FF --set8 48 00 --set8 2E 00 --set8 2F 01 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --set8 0E 00 --set8 0F 52
 * @sweep 3A 0 0 --set8 3A FF --set8 3B FF --set8 48 00 --set8 2E 00 --set8 2F 00 --set8 5E FF --set8 5F F0 --set8 0F 00 --setreg D7 10
 * @sweep 3A 0 0 --set8 3A FF --set8 3B FF --set8 48 00 --set8 2E 00 --set8 2F 00 --set8 5E FF --set8 5F F0 --set8 0F 01 --setreg D7 10
 * @mutant s/(buttons \& 0x0Cu) != 0u/(buttons \& 0x04u) != 0u/
 * @mutant s/(uint8_t)(buttons >> 8)/(uint8_t)buttons/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x5000u/
 * @mutant s/!= 0x52u) {/!= 0x50u) {/
 * @mutant s/OBJ_WAIT, 0x0Au)/OBJ_WAIT, 0x0Bu)/
 * @mutant s/STEER_STEP = 0x4000u/STEER_STEP = 0x2000u/
 * @mutant s/(buttons \& 0x10u)/(buttons \& 0x20u)/
 * @mutant s/set_anim(held, 0x2Eu)/set_anim(held, 0x2Cu)/
 * @mutant s/set_anim(self, 0x50u)/set_anim(self, 0x54u)/
 * @mutant s/== HELD_STATE_10) return;/!= HELD_STATE_10) return;/
 * @mutant s/sor2_w8(SHAKE, 0x1Fu);/sor2_w8(SHAKE, 0x1Eu);/
 * @mutant s/sor2_sound_request(SOUND_SLAM);/sor2_sound_request(0x0427u);/
 * @mutant s/    sor2_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hold_jump_state(in->a[2], (uint16_t)in->d[7], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00CDB2u, call, "sor2_hold_jump_state", 2u)
