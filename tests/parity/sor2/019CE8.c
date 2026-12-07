/*
 * $019CE8 sor2_kind20_walk_about_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0199C0 state 2), which reads no register it
 * leaves.
 *
 * The sweeps put both players at X $10, Y $100 (flag +$49 bit 7 set),
 * the screen at $FFFC22 = 0 and the enemy at Y $100, off the ground
 * (+$5E = -$20), then move its X (|dX|) or Y (|dY|): with move kind 0 and
 * +$D0 = 0 it decides anew this frame (not bold and bold, +$DF 0 and 1);
 * with move kind 1 and +$D0 = $10 it walks and checks (the dX edge $C8
 * and, over random seeds, the odds edge $A0); with the players' +$49
 * cleared and +$DC = 0 no strict target is left, so it stands off any
 * target at base $80; move kinds 2, 3, 4, 6, 7 and 9 run their ways.
 *
 * @from 24900
 * @every 8
 * @sweep 20 0 300 --max 4 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 00 --or8 FFEF49 80 --or8 FFF049 80 --set8 5E FF --set8 5F E0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 00
 * @sweep 20 0 300 --max 4 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 00 --or8 FFEF49 80 --or8 FFF049 80 --set8 5E FF --set8 5F E0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 01
 * @sweep 24 -40 40 --max 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 00 --or8 FFEF49 80 --or8 FFF049 80 --set8 5E FF --set8 5F E0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 00
 * @sweep 24 -40 40 --max 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 00 --or8 FFEF49 80 --or8 FFF049 80 --set8 5E FF --set8 5F E0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 01
 * @sweep 20 190 215 --max 16 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 00 --or8 FFEF49 80 --or8 FFF049 80 --set8 5E FF --set8 5F E0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 10
 * @sweep FFFCDA 0 65535 --step 257 --max 2 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 40 --set8 24 01 --set8 25 00 --or8 FFEF49 80 --or8 FFF049 80 --set8 5E FF --set8 5F E0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 10
 * @sweep 20 0 300 --max 4 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 00 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00
 * @sweep 20 0 300 --step 3 --max 8 --set8 CE 00 --set8 CF 02 --set8 D0 00 --set8 D1 10 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 08
 * @sweep 20 0 300 --step 3 --max 8 --set8 CE 00 --set8 CF 03 --set8 D0 00 --set8 D1 10 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 08
 * @sweep 20 0 300 --step 3 --max 8 --set8 CE 00 --set8 CF 04 --set8 D0 00 --set8 D1 10 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 08
 * @sweep 20 0 300 --step 3 --max 8 --set8 CE 00 --set8 CF 06 --set8 D0 00 --set8 D1 10 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 08
 * @sweep 20 0 300 --step 3 --max 8 --set8 CE 00 --set8 CF 07 --set8 D0 00 --set8 D1 10 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 10 --set8 FFF020 00 --set8 FFF021 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --set8 20 00 --set8 21 10 --set8 24 01 --set8 25 08
 * @sweep D0 0 2 --set8 CE 00 --set8 CF 09 --set8 D0 00 --set8 D1 00
 * @mutant s/ODDS_LOOK = 0xA0u/ODDS_LOOK = 0x90u/
 * @mutant s/FAR = 0xB8u/FAR = 0xB0u/
 * @mutant s/SWOOP_DX = 0xC8u/SWOOP_DX = 0xC0u/
 * @mutant s/DROP_DX = 0x64u/DROP_DX = 0x60u/
 * @mutant s/STAND_OFF = 0x80u/STAND_OFF = 0x70u/
 * @mutant s/NEAR = 0x10u/NEAR = 0x0Cu/
 * @mutant s/LEVEL_DY = 7u/LEVEL_DY = 6u/
 * @mutant s/DIVE_DX = 0x18u/DIVE_DX = 0x14u/
 * @mutant s/WALK_SPEED = 0x0Cu/WALK_SPEED = 0x0Du/
 * @mutant s/PAST_SPEED = 0x10u/PAST_SPEED = 0x11u/
 * @mutant s/sor2_w8(self + OBJ_C5, 0x14u);//
 * @mutant s/(uint16_t)(sor2_enemy_way8(self) ^ 4u)/(uint16_t)(sor2_enemy_way8(self) ^ 2u)/
 * @mutant s/(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4))/(sor2_enemy_way8(self) - sor2_r16(self + OBJ_MOVE_D4))/
 * @mutant s/0x00010000u);/0x00018000u);/
 * @mutant s/0x00008000u);/0x00004000u);/
 * @mutant s/(t->dx + 0x20u)/(t->dx + 0x10u)/
 * @mutant s/t->dy > 1u ? t->dirs/t->dy > 0u ? t->dirs/
 * @mutant s/(d1 \& 2u) << 1/(d1 \& 2u) << 2/
 * @mutant s/sor2_random_below(0x14u) + 0x0Fu/sor2_random_below(0x14u) + 0x0Eu/
 * @mutant s/OBJ_STATE, 0x16u/OBJ_STATE, 0x18u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_walk_about_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x019CE8u, call, "sor2_kind20_walk_about_state", 2u)
