/*
 * $011CA6 sor2_kind46_fuse_fall_state: the item in A2. Its caller
 * $010AF0 reads no register it leaves; work RAM is compared.
 *
 * No recorded route runs kind $46's state 4 (M2.2c-coverage).
 * Reachability is unproven by a route but has a writer: $011BA2 (state 4
 * into the linked object) knocks off the charge a kind $14 holds
 * ($01C566, state $0E), from its release ($01D52A) or its knock-down;
 * no route did that with a charge in hand. The captures are kind $46's
 * bounce ($011CF8, the same caller and A2) replayed from $011CA6
 * (@capture-at), the same captures as 011CF8.c. Every sweep sets state
 * 4. The sweeps: the fuse +$4C at 0 (it goes off) with +$32 bit 1 clear
 * and set; on the ground with a falling Z speed (it bounces) moving
 * right and left (+$2A negative: the signed halving); in the air.
 *
 * @capture-at 011CF8
 * @from 20100
 * @every 1
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 04 --set8 4C 00 --set8 4D 00 --set8 32 80 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 04 --set8 4C 00 --set8 4D 00 --set8 32 82 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 04 --set8 4C 00 --set8 4D 20 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --set8 2E 00 --set8 2F 02 --set8 2A 00 --set8 2B 03 --set8 49 00 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 04 --set8 4C 00 --set8 4D 20 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --set8 2E 00 --set8 2F 03 --set8 2A FF --set8 2B FD --set8 49 00 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 04 --set8 4C 00 --set8 4D 20 --set8 5E FF --set8 5F E0 --set8 2E FF --set8 2F FE --set8 2A 00 --set8 2B 01 --max 64
 * @mutant s/FUSE_GRAVITY = 0x4000u,/FUSE_GRAVITY = 0x8000u,/
 * @mutant s/if ((timer \& 0x8000u) != 0u) {/if (timer == 0u) {/
 * @mutant s/sor2_r32(self + OBJ_MOVE_X) + sor2_r32(self + OBJ_SPEED_X)/sor2_r32(self + OBJ_MOVE_X) - sor2_r32(self + OBJ_SPEED_X)/
 * @mutant s/if ((h \& 0x80000000u) == 0u) {/if ((h \& 0x80000000u) != 0u) {/
 * @mutant s/OBJ_FLAGS_49) | 0x80u));/OBJ_FLAGS_49) | 0x40u));/
 * @mutant s/(uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_X) >> 1)/(sor2_r32(self + OBJ_SPEED_X) >> 1)/
 * @mutant s/OBJ_SPEED_Z) >> 1));/OBJ_SPEED_Z) >> 2));/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Z, 0u - sor2_r32(self + OBJ_SPEED_Z));//
 * @mutant s/(void)sor2_move_in_area(self);/(void)0;/
 * @mutant s/        sor2_item_fuse_go_off(self);/        (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind46_fuse_fall_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011CA6u, call, "sor2_kind46_fuse_fall_state", 2u)
