/*
 * $018B44 sor2_kind26_jump_attack_state: the enemy in A2 and the
 * dispatcher's D3.B, from the enemy dispatcher ($00DDE6, kind $1A's table
 * $0184D2), which reads no register it leaves.
 * The start of state $20 requests sound $021F, which polls the Z80 bus
 * in the driver; it replays like the rest, so the sweeps check the
 * thresholds on both sides and the start itself (animation $38, state
 * $20, the sound) has mutants.
 *
 * @route 2p-ms-air
 * @from 22350
 * @every 1
 * @sweep 20 68 74 --set8 18 00 --set8 19 02 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 2E FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 49 80 --set8 01 02 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 02 --set8 FFF000 00 --set8 FFF001 02 --max 8
 * @sweep 24 6 11 --set8 18 00 --set8 19 02 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 2E FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 49 80 --set8 01 02 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 02 --set8 FFF000 00 --set8 FFF001 02 --set8 21 40 --max 8
 * @sweep 20 0 0 --set8 18 00 --set8 19 02 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 2E FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 49 80 --set8 01 02 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 02 --set8 FFF000 00 --set8 FFF001 02 --set8 21 40 --set8 01 20 --max 16
 * @sweep FFFC22 0 0 --set8 4A 01 --max 32
 * @mutant s/t.dy <= 7u/t.dy <= 8u/
 * @mutant s/t.dx <= 0x46u/t.dx <= 0x47u/
 * @mutant s/!= 0x20u) {/!= 0x22u) {/
 * @mutant s/^    sor2_w32(self + OBJ_HEIGHT, 0u);$//
 * @mutant s/if (frozen(self)) return;//
 * @mutant /^void sor2_kind26_jump_attack_state/,/^}/s/set_anim(self, 0x38u);/set_anim(self, 0x3Au);/
 * @mutant /^void sor2_kind26_jump_attack_state/,/^}/s/sor2_w16(self + OBJ_STATE, 0x20u);/sor2_w16(self + OBJ_STATE, 0x22u);/
 * @mutant s/sor2_sound_request(0x021Fu);/sor2_sound_request(0x0220u);/
 * @mutant /^void sor2_kind26_jump_attack_state/,/^}/s/sor2_enemy_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_jump_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x018B44u, call, "sor2_kind26_jump_attack_state", 2u)
