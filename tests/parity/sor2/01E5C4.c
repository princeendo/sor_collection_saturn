/*
 * $01E5C4 sor2_kind2c_drop_in_land_state: the enemy in A2, from the
 * enemy dispatcher ($00DDE6, table $01D58E state $28), which reads no
 * register it leaves; work RAM and the sound requests are compared.
 *
 * No recorded route runs state $28 (M2.2c-coverage). Its writer is the
 * drop in ($01E59C, inside $01E5A8), which runs when kind $2C's start
 * ($01D5DE) finds +$CE 2 or 3; reachability is unproven (no route
 * spawned a kind $2C with +$CE 2 or 3, and the place records were not
 * searched). The captures are kind $2C's walk ($01D812, the same
 * dispatcher and A2) replayed from $01E5C4 (@capture-at), the same
 * captures as 01D812.c. Every sweep sets state $28. The sweeps: the
 * animation's end (+$1E bit 0); frame 6 in the air (+$40 takes +$2A),
 * frame 6 landing (height 0, Z speed down), frame 5.
 *
 * @capture-at 01D812
 * @from 110263
 * @every 2
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --or8 1E 01 --set8 CE 00 --set8 CF 02 --set8 D0 00 --set8 D1 04 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 1E 00 --set8 18 00 --set8 19 06 --set8 5E FF --set8 5F 00 --set8 2E 00 --set8 2F 01 --set8 2A 00 --set8 2B 03 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 1E 00 --set8 18 00 --set8 19 06 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --set8 2E 00 --set8 2F 01 --set8 2A 00 --set8 2B 03 --set8 16 00 --set8 17 05 --set8 FFFC4C 00 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 1E 00 --set8 18 00 --set8 19 05 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 01 --max 64
 * @mutant s/DROP_FRAME = 6u,/DROP_FRAME = 5u,/
 * @mutant s/DROP_GRAVITY = 0x6000u,/DROP_GRAVITY = 0x4000u,/
 * @mutant s/SHAKE_LAND = 0x1Fu,/SHAKE_LAND = 0x1Eu,/
 * @mutant s/SOUND_LAND = 0x0426u,/SOUND_LAND = 0x0425u,/
 * @mutant s/sor2_w16(self + OBJ_ANIM_TICK, 1u);//
 * @mutant s/if ((h \& 0x80000000u) != 0u) return;/if ((h \& 0x80000000u) == 0u) return;/
 * @mutant s/sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));//
 * @mutant s/sor2_w32(self + OBJ_SPEED_X, 0u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 0u);//
 * @mutant s/OBJ_ANIM_END) \& 0x01u)/OBJ_ANIM_END) \& 0x02u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_drop_in_land_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E5C4u, call, "sor2_kind2c_drop_in_land_state", 2u)
