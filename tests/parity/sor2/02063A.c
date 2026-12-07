/*
 * $02063A sor2_kind50_jump_attack_state: the enemy in A2 and the
 * dispatcher's D3.B, from the enemy dispatcher ($00DDE6, kind $32's table
 * $01F626), which reads no register it leaves.
 * Its start of state $36 beyond $5A across requests sound $021D, which
 * polls the Z80 bus in the driver; it replays like the rest, so the
 * sweeps check the thresholds around it and the start (state $36,
 * animation $38 or $36, the sound) has mutants.
 *
 * @route 2p-ms-air
 * @from 125230
 * @every 1
 * @sweep 20 86 92 --set8 18 00 --set8 19 02 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 2E FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 49 80 --set8 01 02 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 02 --set8 FFF000 00 --set8 FFF001 02 --max 8
 * @sweep 20 98 104 --set8 18 00 --set8 19 02 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 2E FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 49 80 --set8 01 02 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 02 --set8 FFF000 00 --set8 FFF001 02 --max 8
 * @sweep 24 7 12 --set8 18 00 --set8 19 02 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 2E FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 49 80 --set8 01 02 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 02 --set8 FFF000 00 --set8 FFF001 02 --set8 21 40 --max 8
 * @sweep 20 0 0 --set8 18 00 --set8 19 02 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 2E FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 49 80 --set8 01 02 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 02 --set8 FFF000 00 --set8 FFF001 02 --set8 21 40 --set8 01 36 --max 16
 * @sweep FFFC22 0 0 --set8 4A 01 --max 32
 * @mutant s/t.dy <= 9u/t.dy <= 10u/
 * @mutant s/t.dx <= 0x64u/t.dx <= 0x65u/
 * @mutant s/!= 0x36u) {/!= 0x38u) {/
 * @mutant s/t.dx > 0x5Au/t.dx > 0x59u/
 * @mutant s/sor2_sound_request(SOUND_LAND);//
 * @mutant s/sor2_sound_request(0x021Du);/sor2_sound_request(0x021Eu);/
 * @mutant /^void sor2_kind50_jump_attack_state/,/^}/s/set_anim(self, 0x38u);/set_anim(self, 0x3Au);/
 * @mutant /^void sor2_kind50_jump_attack_state/,/^}/s/set_anim(self, 0x36u);/set_anim(self, 0x34u);/
 * @mutant /^void sor2_kind50_jump_attack_state/,/^}/s/sor2_w16(self + OBJ_STATE, 0x36u);/sor2_w16(self + OBJ_STATE, 0x34u);/
 * @mutant /^void sor2_kind50_jump_attack_state/,/^}/s/sor2_enemy_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_jump_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x02063Au, call, "sor2_kind50_jump_attack_state", 2u)
