/*
 * $01DDBC sor2_kind2c_thrown: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01D58E state $0A), which reads no register it leaves;
 * work RAM and the sound requests are compared. Sweeps: the wait +$4A;
 * down (+$48 bit 3) at and before the animation's end; bouncing (bit 2)
 * about the ground; a thrown landing (bit 7, speed and height 0) with
 * the health about the damage, with and without lives.
 *
 * @every 3
 * @from 110400
 * @sweep FFFC22 0 0 --or8 4A 01 --max 32
 * @sweep FFFC22 0 0 --set8 48 08 --or8 1E 01 --set8 DE 08 --max 64
 * @sweep 18 -2 2 --set8 48 08 --set8 1E 00 --set8 16 00 --set8 17 01 --max 64
 * @sweep 5E -2 2 --set8 48 04 --or8 1E 01 --max 64
 * @sweep 80 -16 16 --step 4 --set8 48 80 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00 --set8 8E 00 --set8 8F 10 --max 32
 * @sweep 80 -16 16 --step 4 --set8 48 80 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00 --set8 8E 00 --set8 8F 10 --set8 82 00 --set8 83 00 --max 32
 * @sweep FFFC22 0 0 --set8 48 00 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00 --max 32
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/x - d : x + d/x + d : x - d/
 * @mutant s/nvz = vz + 0x4000u/nvz = vz + 0x3000u/
 * @mutant s/life <= damage/life < damage/
 * @mutant s/+ 0x68u/+ 0x60u/
 * @mutant s/0x1509u/0x1508u/
 * @mutant s/>> 1));/>> 2));/
 * @mutant s/0xFFFE4000u/0xFFFE8000u/
 * @mutant s/OBJ_TIMER_50, 0x14u/OBJ_TIMER_50, 0x15u/
 * @mutant s/0xFFE00000u/0xFFF00000u/
 * @mutant s/set_anim(self, 0x18u);/set_anim(self, 0x1Au);/
 * @mutant s/sor2_enemy_cry(self);/sor2_enemy_cry2(self);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 6u);/sor2_w16(self + OBJ_STATE, 8u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_thrown(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01DDBCu, call, "sor2_kind2c_thrown", 2u)
