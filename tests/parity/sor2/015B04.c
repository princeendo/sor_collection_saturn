/*
 * $015B04 sor2_electra_walk: Electra in A2, from the enemy dispatcher
 * ($00DDE6, table $0158F8 state 2), which reads no register it leaves.
 * Her jump (state $1E) requests the sound $0208, which reads the Z80 bus
 * in the driver; those captures replay and are compared since
 * 2026-12-07, with the jump's own writes and its thresholds from above
 * (target animation $30, distance $18; the last sweep gives both
 * players animation $30). The free effect count's limit 9
 * has no sweep (it would need all thirteen slots set). The route without
 * the held life runs the spark chain ($015D94, $015DCC, lifted inside it)
 * at tick 22080: its captures start at 22000.
 *
 * @every 1
 * @nohold-every 1
 * @nohold-from 22000
 * @sweep CE 0 9 --set8 CE 00 --set8 CF 00 --max 32
 * @sweep CE 0 9 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep 20 -200 200 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 24
 * @sweep 24 -24 24 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 48
 * @sweep 20 -170 170 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 04 --set8 FC 00 --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFF00E 00 --set8 FFF00F 00 --set8 FFFC22 FF --set8 FFFC23 80 --max 16
 * @sweep 20 -170 170 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 04 --set8 FC FF --set8 FD 00 --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFF00E 00 --set8 FFF00F 00 --set8 FFFC22 FF --set8 FFFC23 80 --max 16
 * @sweep 20 -170 170 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 04 --set8 FC FF --set8 FD FF --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFF00E 00 --set8 FFF00F 00 --set8 FFFC22 FF --set8 FFFC23 80 --max 16
 * @sweep 20 -170 170 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 00 --set8 FC 80 --max 16
 * @sweep 20 -100 100 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 04 --set8 FFEF5E 00 --set8 FFEF5F 10 --set8 FFF05E 00 --set8 FFF05F 10 --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFF00E 00 --set8 FFF00F 00 --max 16
 * @sweep FFFC22 -400 400 --step 8 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 04 --set8 FC FF --set8 21 60 --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFF00E 00 --set8 FFF00F 00 --max 16
 * @sweep FFFC22 0 0 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00 --max 64
 * @sweep CE 0 1 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 02 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 32
 * @sweep FFEF0E 0 1 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 04 --set8 FFEF0E 00 --set8 FFEF0F 2E --set8 FFF00E 00 --set8 FFF00F 2E --set8 21 40 --max 16
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 C0 --set8 D1 00 --max 32
 * @sweep FFEF0E 2 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 FFEF49 80 --set8 FFF049 80 --set8 DF 04 --set8 FFEF0E 00 --set8 FFEF0F 2E --set8 FFF00E 00 --set8 FFF00F 30 --set8 21 40 --max 16
 * @mutant s/t.dist > 0x98u/t.dist > 0x90u/
 * @mutant s/t.dist < 0x18u/t.dist < 0x19u/
 * @mutant s/t.dy > 7u ||/t.dy > 8u ||/
 * @mutant s/if (t.dx < 0xA0u) {/if (t.dx < 0x98u) {/
 * @mutant s/OBJ_LEVEL) >= 4u/OBJ_LEVEL) >= 5u/
 * @mutant s/OBJ_ANIM) >= 0x30u/OBJ_ANIM) >= 0x2Eu/
 * @mutant s/OBJ_HEIGHT) != 0u/OBJ_HEIGHT) == 0u/
 * @mutant s/t->dx > 0x1Cu ?/t->dx > 0x1Eu ?/
 * @mutant s/(t->dx - 0x1Cu) >> 1)/(t->dx - 0x1Cu) >> 2)/
 * @mutant s/t->dx > 0x55u/t->dx > 0x50u/
 * @mutant s/sor2_r8(self + 0xFCu)/sor2_r8(self + 0xFDu)/
 * @mutant s/sor2_r8(self + 0xFDu)) {/sor2_r8(self + 0xFCu)) {/
 * @mutant s/sor2_count_free_effects() < 9u/sor2_count_free_effects() < 14u/
 * @mutant s/t->dy > 1u ?/t->dy > 2u ?/
 * @mutant s/(d1 \& 2u) \* 2u/(d1 \& 2u) * 1u/
 * @mutant s/0x14u) + 0x19u/0x14u) + 0x18u/
 * @mutant s/OBJ_MOVE_D6, 8u/OBJ_MOVE_D6, 9u/
 * @mutant s/0x0Au) + 4u/0x0Au) + 5u/
 * @mutant s/t->dy <= 6u \&\& t->dx < 0xA0u/t->dy <= 7u \&\& t->dx < 0xA0u/
 * @mutant s/t->dy <= 6u \&\& t->dx < 0xA0u/t->dy <= 6u \&\& t->dx < 0x98u/
 * @mutant s/OBJ_FLAGS_49) \& 0x80u) != 0u \&\& t->dy/OBJ_FLAGS_49) \& 0x40u) != 0u \&\& t->dy/
 * @mutant s/WALK_ANIM = 0x1Eu/WALK_ANIM = 0x1Cu/
 * @mutant s/WHIP_SOUND = 0x042Bu/WHIP_SOUND = 0x042Cu/
 * @mutant s/OBJ_STATE, 0x1Au/OBJ_STATE, 0x1Bu/
 * @mutant s/set_anim(self, 0x36u)/set_anim(self, 0x34u)/
 * @mutant s/sor2_enemy_way8(self) ^ 4u/sor2_enemy_way8(self) ^ 2u/
 * @mutant s/(void)sor2_pick_target(self);//
 * @mutant s/stand_off(self, 0x90u)/stand_off(self, 0x80u)/
 * @mutant s/OBJ_MOVE_D6, 0x0Cu/OBJ_MOVE_D6, 0x0Du/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 2u);/sor2_w16(self + OBJ_MOVE_D0, 3u);/
 * @mutant s/OBJ_MOVE_D0) != 1u/OBJ_MOVE_D0) != 2u/
 * @mutant s/sor2_enemy_move6(self);/sor2_enemy_move0(self);/
 * @mutant s/(void)sor2_enemy_choose_move(self);/sor2_enemy_move0(self);/
 * @mutant s/if ((n \& 0x8000u) != 0u) decide/if ((n \& 0x4000u) != 0u) decide/
 * @mutant s/sor2_face_target_every8(self, t.dirs)/sor2_face_target_every8(self, (uint16_t)(t.dirs ^ 1u))/
 * @mutant s/0x9Cu));/0x9Au));/
 * @mutant s/- 0x2Bu)/- 0x2Au)/
 * @mutant s/i < 8u; i++) obj = spark_link/i < 7u; i++) obj = spark_link/
 * @mutant /^static void jump/,/^}/s/set_anim(self, 0x34u);/set_anim(self, 0x32u);/
 * @mutant /^static void jump/,/^}/s/sor2_w16(self + OBJ_STATE, 0x1Eu);/sor2_w16(self + OBJ_STATE, 0x1Cu);/
 * @mutant /^static void jump/,/^}/s/sor2_w16(self + OBJ_MOVE_D0, 0u);/sor2_w16(self + OBJ_MOVE_D0, 1u);/
 * @mutant s/JUMP_SOUND = 0x0208u/JUMP_SOUND = 0x0209u/
 * @mutant s/t.dist < 0x18u/t.dist < 0x17u/
 * @mutant s/OBJ_ANIM) >= 0x30u/OBJ_ANIM) >= 0x31u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_electra_walk(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015B04u, call, "sor2_electra_walk", 2u)
