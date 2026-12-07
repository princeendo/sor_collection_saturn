/*
 * $01201A sor2_kind36_walk_state: the enemy in A2. The pass reads no
 * register it leaves; work RAM and the sound requests are compared. The
 * sweeps place the first player (a candidate, free, its +$50 0) on the
 * same row and 8 rows off, from 0 to 200 across, with the move run out
 * (decide anew; +$FE $64: the far count always drawn); a player in the
 * air from 0 to 100 across and 0 to 16 in depth with +$C5 0 and 1 and
 * +$FF $64 (the leap always drawn) or 0 (never); and each move kind 0 to
 * $0C with its count run out and not. Then move kind 1 with the player
 * $90 to $A8 across (the check's $A0), and no candidate player (+$49
 * bit 7 clear on both: no strict target) from 0 to 160 across.
 *
 * @from 75100
 * @every 4
 * @sweep FFEF20 0 200 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 FE 64 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --max 4
 * @sweep FFEF20 0 200 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 FE 64 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 08 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --max 4
 * @sweep FFEF20 0 100 --set8 C5 00 --set8 FF 64 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E FF --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --max 4
 * @sweep FFEF24 0 16 --set8 C5 00 --set8 FF 64 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E FF --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --max 4
 * @sweep FFFC22 0 0 --set8 C5 01 --set8 FF 64 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 10 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E FF --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --max 16
 * @sweep CE 0 12 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep CE 0 12 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 05 --max 32
 * @sweep FFEF20 0 100 --step 4 --set8 C5 00 --set8 FF 00 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E FF --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --max 4
 * @sweep FFEF20 0 24 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 90 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --max 4
 * @sweep FFEF20 0 160 --step 4 --set8 D0 00 --set8 D1 05 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFEF49 00 --set8 FFF049 00 --max 4
 * @mutant s/t.dx < 0x50u \&\& t.dy < 0x0Cu/t.dx < 0x4Fu \&\& t.dy < 0x0Cu/
 * @mutant s/t.dx < 0x50u \&\& t.dy < 0x0Cu/t.dx < 0x50u \&\& t.dy < 0x0Du/
 * @mutant s/OBJ_HEIGHT) == 0u) {/OBJ_HEIGHT) != 0u) {/
 * @mutant s/sor2_w8(self + OBJ_LEAP, 1u);//
 * @mutant s/if (t.dist > 0xB8u) {/if (t.dist > 0xB7u) {/
 * @mutant s/if (t.dy > 7u) {/if (t.dy > 8u) {/
 * @mutant s/t.dist < 0x6Eu/t.dist < 0x6Du/
 * @mutant s/if (t.dx >= 0x5Fu) {/if (t.dx >= 0x60u) {/
 * @mutant s/if (t.dx < 0x28u) {/if (t.dx < 0x27u) {/
 * @mutant s/dx < 0x1Eu ? 0x0Bu/dx < 0x1Du ? 0x0Bu/
 * @mutant s/dx < 0x41u ? 9u/dx < 0x40u ? 9u/
 * @mutant s/sor2_r16(obj + OBJ_COUNT_50) == 0u/sor2_r16(obj + OBJ_COUNT_50) != 1u/
 * @mutant s/sor2_w16(self + OBJ_COUNT, 0x10u);/sor2_w16(self + OBJ_COUNT, 0x0Fu);/
 * @mutant s/\& 1u) ^ 1u);/\& 1u));/
 * @mutant s/t->dy <= 6u \&\& t->dx < 0xA0u/t->dy <= 6u \&\& t->dx < 0x9Fu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x16u);/sor2_w16(self + OBJ_STATE, 0x18u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x22u);/sor2_w16(self + OBJ_STATE, 0x20u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x24u);/sor2_w16(self + OBJ_STATE, 0x26u);/
 * @mutant s/set_anim(self, 0x36u);/set_anim(self, 0x34u);/
 * @mutant s/SOUND_SWING = 0x074Cu/SOUND_SWING = 0x074Eu/
 * @mutant s/SOUND_LEAP = 0x074Du/SOUND_LEAP = 0x074Eu/
 * @mutant s/(sor2_enemy_way8(self) ^ 4u)/(sor2_enemy_way8(self) ^ 2u)/
 * @mutant s/sor2_enemy_walk_step(self, 4u)/sor2_enemy_walk_step(self, 2u)/
 * @mutant s/sor2_enemy_stand_off(self, 0x80u)/sor2_enemy_stand_off(self, 0x60u)/
 * @mutant s/sor2_random_below(0x14u) + 0x0Fu/sor2_random_below(0x14u) + 0x0Eu/
 * @mutant s/(uint8_t)(r + sor2_r8(self + OBJ_COUNT_BASE))/(uint8_t)(r + sor2_r8(self + OBJ_COUNT_RANGE))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind36_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01201Au, call, "sor2_kind36_walk_state", 2u)
