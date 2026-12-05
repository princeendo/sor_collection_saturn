/*
 * $014664 sor2_kind12_walk_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $014426 state 2), which reads no register it
 * leaves. With no target (or one in state 8 or $0A) it laughs: the
 * sound $0213 takes the Z80 bus in the driver, so those replays do not
 * finish; the sweeps check the laugh only where it plays no sound
 * (animation $38 already, frame +$18 or sequence +$16 not 1). One later
 * route capture (frame 108420, past Stage 1) rides an object ($00F7AC,
 * outside the slice); @every 1 keeps to the first 512 calls.
 *
 * @every 1
 * @sweep CE 0 14 --set8 CE 00 --set8 CF 00 --max 32
 * @sweep CE 0 14 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep CE 0 14 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 32 00 --max 32
 * @sweep CE 0 14 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --or8 32 01 --max 32
 * @sweep 20 -200 200 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 24
 * @sweep 20 -200 200 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --or8 32 01 --max 24
 * @sweep 24 -24 24 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 48
 * @sweep 24 -24 24 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --or8 32 01 --max 48
 * @sweep FFFC22 -400 400 --step 8 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --or8 32 01 --max 32
 * @sweep 18 0 2 --set8 0E 00 --set8 0F 38 --set8 18 00 --set8 19 02 --set8 16 00 --set8 17 01 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 32
 * @sweep 16 0 2 --set8 0E 00 --set8 0F 38 --set8 18 00 --set8 19 01 --set8 16 00 --set8 17 02 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 32
 * @sweep FFFC22 0 0 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00 --max 64
 * @sweep FFEF00 0 2 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 08 --set8 FFF000 00 --set8 FFF001 08 --set8 0E 00 --set8 0F 38 --set8 18 00 --set8 19 00 --max 32
 * @sweep 20 -200 200 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --or8 32 01 --set8 FFFC22 FF --set8 FFFC23 80 --max 16
 * @sweep 20 -200 200 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 32 00 --max 16
 * @sweep 20 -200 200 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 25 10 --set8 32 00 --max 16
 * @sweep 20 -200 200 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 32 00 --max 16
 * @sweep FFFC22 -400 400 --step 8 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 21 80 --or8 32 01 --max 16
 * @sweep 40 0 1 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 05 --set8 40 00 --set8 41 01 --max 32
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 C0 --set8 D1 00 --max 32
 * @mutant s/t.dist > 0xB8u/t.dist > 0xB0u/
 * @mutant s/t.dist < 0x18u/t.dist < 0x19u/
 * @mutant s/if (t.dy <= 7u) {/if (t.dy <= 8u) {/
 * @mutant s/t.dx < 0x78u/t.dx < 0x70u/
 * @mutant s/OBJ_MOVE, 0x0Cu/OBJ_MOVE, 0x0Du/
 * @mutant s/t.dx <= 0x32u/t.dx <= 0x30u/
 * @mutant s/OBJ_MOVE, 8u/OBJ_MOVE, 9u/
 * @mutant s/OBJ_MOVE_D6, 0x10u/OBJ_MOVE_D6, 0x11u/
 * @mutant s/t.dy > 1u/t.dy > 2u/
 * @mutant s/(d1 \& 2u) \* 2u/(d1 \& 2u) * 1u/
 * @mutant s/0x0Au) + 0x14u/0x0Au) + 0x15u/
 * @mutant s/t->dx >= 0x50u/t->dx >= 0x48u/
 * @mutant s/OBJ_MOVE, 0x0Eu/OBJ_MOVE, 0x0Fu/
 * @mutant s/t->dy <= 7u \&\& t->dx/t->dy <= 6u \&\& t->dx/
 * @mutant s/t->dx < 0x82u/t->dx < 0x80u/
 * @mutant s/OBJ_FRAME) != 1u/OBJ_FRAME) != 2u/
 * @mutant s/OBJ_ANIM_16) != 1u/OBJ_ANIM_16) != 2u/
 * @mutant s/JUMP_SOUND = 0x074Cu/JUMP_SOUND = 0x074Eu/
 * @mutant s/LEAP_SOUND = 0x074Du/LEAP_SOUND = 0x074Eu/
 * @mutant s/OBJ_STATE, 0x16u/OBJ_STATE, 0x17u/
 * @mutant s/OBJ_STATE, 0x18u/OBJ_STATE, 0x19u/
 * @mutant s/OBJ_STATE, 0x1Cu/OBJ_STATE, 0x1Du/
 * @mutant s/OBJ_STATE, 0x1Eu/OBJ_STATE, 0x1Fu/
 * @mutant s/OBJ_STATE, 0x1Au/OBJ_STATE, 0x1Bu/
 * @mutant s/set_anim(self, 0x3Eu)/set_anim(self, 0x3Cu)/
 * @mutant s/(void)sor2_pick_target(self);//
 * @mutant s/target_state == 8u/target_state == 6u/
 * @mutant s/target_state == 0x0Au/target_state == 0x0Cu/
 * @mutant s/stand_off(self, 0x70u)/stand_off(self, 0x78u)/
 * @mutant s/OBJ_MOVE_D6, 0x0Cu/OBJ_MOVE_D6, 0x0Du/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 2u);/sor2_w16(self + OBJ_MOVE_D0, 3u);/
 * @mutant s/sor2_enemy_way8(self) ^ 4u/sor2_enemy_way8(self) ^ 2u/
 * @mutant s/(sor2_enemy_way8(self) + sor2_r16/(sor2_enemy_way8(self) - sor2_r16/
 * @mutant s/^    if (!holds_item(self)) {/    if (holds_item(self)) {/
 * @mutant s/^            if (!holds_item(self)) {/            if (holds_item(self)) {/
 * @mutant s/^        if (holds_item(self)) {/        if (!holds_item(self)) {/
 * @mutant s/if (!holds_item(self) \&\& t->dx/if (holds_item(self) \&\& t->dx/
 * @mutant s/draw(self, 0xFFu, 0xFEu)/draw(self, 0xFEu, 0xFFu)/
 * @mutant s/^            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFCu));/            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFCu, 0xFDu));/
 * @mutant s/sor2_r16(self + OBJ_MOVE) + 1u)/sor2_r16(self + OBJ_MOVE) + 2u)/
 * @mutant s/sor2_w32(self + OBJ_LAST_SPEED_X, 0u);//
 * @mutant s/OBJ_MOVE_D0, 7u/OBJ_MOVE_D0, 6u/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D2, 0u);//
 * @mutant s/if ((n \& 0x8000u) != 0u) decide/if ((n \& 0x4000u) != 0u) decide/
 * @mutant s/if (sor2_take_item_slot().found) {/if (!sor2_take_item_slot().found) {/
 * @mutant s/draw(self, 0xF7u, 0xF6u)/draw(self, 0xF6u, 0xF7u)/
 * @mutant s/} else if (sor2_off_screen_x(self)) {/} else if (!sor2_off_screen_x(self)) {/
 * @mutant s/sor2_face_target_every8(self, any.dirs)/sor2_face_target_every8(self, (uint16_t)(any.dirs ^ 1u))/
 * @mutant s/sor2_face_target_every8(self, t.dirs)/sor2_face_target_every8(self, (uint16_t)(t.dirs ^ 1u))/
 * @mutant s/sor2_enemy_move6(self);/sor2_enemy_move0(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind12_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014664u, call, "sor2_kind12_walk_state", 2u)
