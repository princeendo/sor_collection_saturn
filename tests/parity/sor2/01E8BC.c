/*
 * $01E8BC sor2_kind30_walk_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01E674), which reads no register it leaves.
 * Sweeps set each move kind +$CE (0-$0A) and the counter +$D0 to 0, so
 * every kind's code and the decision run. Sound requests that read the
 * Z80 or YM bus (2 of the 512 captures, and move kind 9's throw, sound
 * $0232, which the second sweep runs) replay and are compared since
 * 2026-12-07.
 *
 * @from 126300
 * @every 1
 * @sweep CE 0 10 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 10 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep 20 -256 256 --step 4 --max 8 --set8 CE 00 --set8 CF 0A
 * @sweep 24 -16 16 --max 8 --set8 CE 00 --set8 CF 0A --set8 FFFC22 00 --set8 FFFC23 00 --set8 20 00 --set8 21 34 --set8 FFFC26 00 --set8 FFFC27 00 --set8 24 00 --set8 25 A0
 * @sweep FFFC22 0 0 --set8 FFEF49 00 --set8 FFF049 00
 * @sweep FFFC22 0 0 --set8 FFEF49 00 --set8 FFF049 00 --set8 FFEF00 00 --set8 FFEF01 08 --set8 FFF000 00 --set8 FFF001 08
 * @mutant s/t.dist > 0xB8u/t.dist > 0xA8u/
 * @mutant s/t.dx < 0x3Au) {/t.dx < 0x30u) {/
 * @mutant s/0x14u) + 0x0Fu/0x14u) + 0x10u/
 * @mutant s/OBJ_MOVE_D6, 0x20u/OBJ_MOVE_D6, 0x22u/
 * @mutant s/WALK_ANIM = 2u/WALK_ANIM = 4u/
 * @mutant s/edge = x > 0x30;/edge = x > 0x28;/
 * @mutant s/way = x > 0xA0 ? 1u : 7u;/way = x > 0xA0 ? 7u : 1u;/
 * @mutant s/if (below <= 8) {/if (below <= 4) {/
 * @mutant s/OBJ_STATE, 0x24u/OBJ_STATE, 0x26u/
 * @mutant s/sor2_enemy_stand_off(self, 0x60u)/sor2_enemy_stand_off(self, 0x50u)/
 * @mutant s/state != 8u \&\& //
 * @mutant s/OBJ_FRAME, 0x13u/OBJ_FRAME, 0x12u/
 * @mutant s/(sor2_enemy_way8(self) ^ 4u)/sor2_enemy_way8(self)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x16u);/sor2_w16(self + OBJ_STATE, 0x18u);/
 * @mutant s/            set_anim(self, 0x30u);/            set_anim(self, 0x32u);/
 * @mutant s/SOUND_THROW = 0x0232u/SOUND_THROW = 0x0233u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E8BCu, call, "sor2_kind30_walk_state", 2u)
