/*
 * $0165B2 sor2_kind18_walk_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $016350 state 2), which reads no register it
 * leaves.
 *
 * @every 27
 * @sweep 20 -200 200 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --poke 40 1 --max 24
 * @sweep FFFC22 0 300 --step 2 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFF05E 00 --set8 FFF05F 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 FD FF --set8 FFFC22 FF --set8 FFFC23 00 --max 16
 * @sweep 20 -20 20 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 90 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 90 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --or8 FFEF0F 01 --or8 FFF00F 01 --set8 CE 00 --set8 CF 01 --max 24
 * @sweep 20 -150 150 --step 2 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00 --max 16
 * @sweep 24 -24 24 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 48
 * @sweep 20 -120 120 --step 3 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 05 --set8 FC FF --set8 FD FF --max 24
 * @sweep 20 -120 120 --step 3 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 04 --set8 FC FF --set8 FD 00 --max 24
 * @sweep 20 -120 120 --step 3 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DF 05 --set8 FC 00 --set8 FD 00 --max 24
 * @sweep 20 -60 60 --set8 CE 00 --set8 CF 01 --max 24
 * @sweep 24 -12 12 --set8 CE 00 --set8 CF 01 --max 24
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 05 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 07 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 08 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep D0 0 2 --set8 D0 00 --set8 D1 00 --set8 CE 00 --set8 CF 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 32
 * @sweep D0 0 2 --set8 D0 00 --set8 D1 00 --set8 CE 00 --set8 CF 01 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 32
 * @sweep 20 -200 200 --step 4 --set8 CE 00 --set8 CF 02 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 16
 * @sweep FFFC22 0 0 --set8 FFEF49 00 --set8 FFF049 00 --max 64
 * @mutant s/t.dist >= 0x18u/t.dist >= 0x19u/
 * @mutant s/t.dist > 0xA0u/t.dist > 0x90u/
 * @mutant s/t.dy > 7u/t.dy > 8u/
 * @mutant s/t.dx >= 0x14u/t.dx >= 0x18u/
 * @mutant s/if ((t.dirs \& 4u) == 0u) {/if ((t.dirs \& 2u) == 0u) {/
 * @mutant s/ODDS_FACING : ODDS_SAME/ODDS_SAME : ODDS_FACING/
 * @mutant s/} else if (t->dx < 0xA0u) {/} else if (t->dx < 0x90u) {/
 * @mutant s/t->dx <= 0x32u/t->dx <= 0x28u/
 * @mutant s/sor2_random() >= 0x3000u/sor2_random() >= 0x2000u/
 * @mutant s/OBJ_LEVEL) < 5u/OBJ_LEVEL) < 4u/
 * @mutant s/vx = (uint32_t)-vx;//
 * @mutant s/LEAP_SOUND = 0x0434u/LEAP_SOUND = 0x0435u/
 * @mutant s/x <= 0x38/x <= 0x30/
 * @mutant s/x >= 0x108/x >= 0x100/
 * @mutant s/set8(target + OBJ_FLAGS_49, 0x10u);//
 * @mutant s/t->dy > 1u ? t->dirs/t->dy > 2u ? t->dirs/
 * @mutant s/(d1 \& 2u) \* 2u/(d1 \& 2u) * 1u/
 * @mutant s/sor2_random_below(0x14u) + 0x19u/sor2_random_below(0x14u) + 0x18u/
 * @mutant s/(uint16_t)(t->dx + t->dy) < 0x16u/(uint16_t)(t->dx + t->dy) < 0x15u/
 * @mutant s/t->dy <= 6u/t->dy <= 7u/
 * @mutant s/t->dx < 0xA0u)))/t->dx < 0x90u)))/
 * @mutant s/sor2_enemy_way8(self) ^ 4u/sor2_enemy_way8(self) ^ 2u/
 * @mutant s/OBJ_STATE, 0x18u/OBJ_STATE, 0x1Au/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 2u);/sor2_w16(self + OBJ_MOVE_D0, 3u);/
 * @mutant s/stand_off(self, 0x78u)/stand_off(self, 0x70u)/
 * @mutant s/OBJ_MOVE_D6, 0x0Cu/OBJ_MOVE_D6, 0x0Du/
 * @mutant s/OBJ_MOVE_D0) != 1u/OBJ_MOVE_D0) != 2u/
 * @mutant s/x > 0xA0 ? 0u : 1u/x > 0x90 ? 0u : 1u/
 * @mutant s/x > 0x140/x > 0x130/
 * @mutant s/(uint8_t)sor2_random() < 0xA0u/(uint8_t)sor2_random() < 0x90u/
 * @mutant s/sor2_random_below(3u) - 1u/sor2_random_below(3u) - 2u/
 * @mutant s/sor2_w32(self + OBJ_LAST_SPEED_X, 0u);//
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 0x0Eu);/sor2_w16(self + OBJ_MOVE_D0, 0x0Fu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind18_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0165B2u, call, "sor2_kind18_walk_state", 2u)
