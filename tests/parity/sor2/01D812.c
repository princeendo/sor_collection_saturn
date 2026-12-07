/*
 * $01D812 sor2_kind2c_walk_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01D58E), which reads no register it leaves.
 * Sweeps set each move kind +$CE (0-$0D), with the counter +$D0 as it is
 * and at 0, so every kind's code and the decision run. The geometry
 * sweeps place player 1 at X $0100, Y $0100 (able to be hit, player 2
 * far off), the camera so that self's screen X is $A0 at X $0100, and
 * move self across or in depth around it, at levels 0, 4 and 5 (+$DF),
 * with the swing's odds +$FF $80: every distance test of the decision
 * ($01DAC0) and of the check ($01D8FA) runs. The air sweeps step the
 * frame +$18 for kinds 9 and $0A, landing (+$5E and +$C4 0) or not.
 * Later sweeps put self $CC to $DC from the target on screen (the
 * check's reach), off the ground for the check, standing with speeds and
 * a grip to replace, and shooting with exactly four effect slots free.
 * The swing's test |dX| < $DC has no mutant: it runs only within $B8
 * (|dX| + |dY|), so it always holds.
 *
 * @from 110263
 * @every 2
 * @sweep CE 0 13 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 13 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep 20 -240 240 --step 8 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 05 --set8 FF 80
 * @sweep 20 -240 240 --step 8 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 00 --set8 FF 80
 * @sweep 20 -40 40 --step 4 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 04 --set8 82 00 --set8 83 00 --set8 80 00 --set8 81 10
 * @sweep 24 -12 12 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 20 01 --set8 21 40 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 05 --set8 FF 80
 * @sweep 20 0 96 --step 8 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFEF0E 00 --set8 FFEF0F 30 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 05
 * @sweep 20 0 96 --step 8 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFEF5E 00 --set8 FFEF5F 08 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 05
 * @sweep 20 -240 240 --step 8 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 01 --set8 5E 00 --set8 5F 00 --set8 DF 05
 * @sweep 18 0 12 --set8 18 00 --set8 19 00 --set8 1E 00 --set8 CE 00 --set8 CF 09 --set8 5E 00 --set8 5F 00 --set8 C4 00 --set8 C5 00
 * @sweep 18 0 12 --set8 18 00 --set8 19 00 --set8 1E 00 --set8 CE 00 --set8 CF 0A --set8 5E 00 --set8 5F 00 --set8 C4 00 --set8 C5 00
 * @sweep 18 0 12 --set8 18 00 --set8 19 00 --set8 1E 00 --set8 CE 00 --set8 CF 0A --set8 C4 FF --set8 5E 00
 * @sweep 20 0 16 --step 4 --max 8 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 CC --set8 FFFC22 FE --set8 FFFC23 CC --set8 CE 00 --set8 CF 01 --set8 5E 00 --set8 5F 00
 * @sweep 20 0 64 --step 8 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --or8 FFEF49 80 --set8 FFF020 07 --set8 FFF021 00 --set8 FFF024 07 --set8 FFF025 00 --set8 24 01 --set8 25 00 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 01 --set8 5E 00 --set8 5F 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 05 --set8 44 01 --set8 40 01 --set8 C8 00 --set8 FE 05
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0B --set8 D0 00 --set8 D1 00 --set8 FFFA60 FF --set8 FFFA80 FF --set8 FFFAA0 FF --set8 FFFAC0 FF --set8 FFFAE0 FF --set8 FFFB00 FF --set8 FFFB20 FF --set8 FFFB40 FF --set8 FFFB60 FF --set8 FFFB80 00 --set8 FFFB81 00 --set8 FFFBA0 00 --set8 FFFBA1 00 --set8 FFFBC0 00 --set8 FFFBC1 00 --set8 FFFBE0 00 --set8 FFFBE1 00
 * @mutant s/t.dist <= 0x1Eu/t.dist <= 0x16u/
 * @mutant s/>= 4u \&\& sor2_r16(self + OBJ_LIVES)/>= 5u \&\& sor2_r16(self + OBJ_LIVES)/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 2u);/sor2_w16(self + OBJ_MOVE, 3u);/
 * @mutant s/t.dist > 0xB8u/t.dist > 0xA8u/
 * @mutant s/t.dy > 7u ||/t.dy > 5u ||/
 * @mutant s/t.dx < 0x56u/t.dx < 0x50u/
 * @mutant s/OBJ_ANIM) < 0x30u/OBJ_ANIM) < 0x40u/
 * @mutant s/OBJ_LEVEL) >= 5u/OBJ_LEVEL) >= 6u/
 * @mutant s/draw_kind(self, 0x0Cu, OBJ_DRAW_FD)/draw_kind(self, 0x0Cu, OBJ_DRAW_FC)/
 * @mutant s/t.dx < 0x78u/t.dx < 0x70u/
 * @mutant s/OBJ_LEVEL) >= 2u/OBJ_LEVEL) != 2u/
 * @mutant s/(uint8_t)sor2_random() </(uint8_t)sor2_random() >/
 * @mutant s/set_anim(self, 0x34u)/set_anim(self, 0x36u)/
 * @mutant s/0x14u) + 0x0Fu/0x14u) + 0x10u/
 * @mutant s/sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);//
 * @mutant s/t->dy <= 7u \&\& t->dx < 0xDCu/t->dy <= 7u \&\& t->dx < 0xD0u/
 * @mutant s/sor2_r16(self + OBJ_HEIGHT) == 0u \&\& t->found/t->found/
 * @mutant s/frame != 4u/frame != 5u/
 * @mutant s/frame < 6u/frame < 7u/
 * @mutant s/rise + 0x4000u/rise + 0x4400u/
 * @mutant s/FREE_SHOTS = 4u/FREE_SHOTS = 5u/
 * @mutant s/0x200u/0x100u/
 * @mutant s/? 0x18u : 0x1Au/? 0x1Au : 0x18u/
 * @mutant s/SOUND_SHOTS = 0x074Eu/SOUND_SHOTS = 0x074Fu/
 * @mutant s/(sor2_enemy_way8(self) ^ 4u)/sor2_enemy_way8(self)/
 * @mutant s/(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4))/sor2_enemy_way8(self)/
 * @mutant s/sor2_w8(self + OBJ_GRIP, sor2_r8(self + OBJ_GRIP_FE));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D812u, call, "sor2_kind2c_walk_state", 2u)
