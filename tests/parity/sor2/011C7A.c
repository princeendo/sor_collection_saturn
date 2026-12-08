/*
 * $011C7A sor2_kind46_fuse_count_state: the item in A2. Its caller
 * $010AF0 reads no register it leaves; work RAM is compared.
 *
 * No recorded route runs kind $46's states 2, 8 and $0A (M2.2c-coverage).
 * Reachability is unproven: the player's pick-up ($00497C) writes state
 * 2 into any object outside kinds $8C-$94 with +$32 bit 7 and +$49 bit 7
 * set and the height +$5E 0, which a landed charge has ($011CF8,
 * $011CA6); no route picked one up. The captures are kind $46's bounce
 * ($011CF8, the same caller and A2) replayed from $011C7A (@capture-at),
 * the same captures as 011CF8.c (+$34 is the kind $14 that threw it).
 * Every sweep sets state 8. The sweeps: the fuse +$4C at 0 (it goes off)
 * not held, held (+$32 bit 0, the holder +$34 loses its bit 0) and with
 * +$32 bit 1 set (cleared first, so state $0A parts); the fuse at 5.
 *
 * @capture-at 011CF8
 * @from 20100
 * @every 1
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 08 --set8 4C 00 --set8 4D 00 --set8 32 80 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 08 --set8 4C 00 --set8 4D 00 --set8 32 81 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 08 --set8 4C 00 --set8 4D 00 --set8 32 83 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 08 --set8 4C 00 --set8 4D 05 --set8 32 83 --max 64
 * @mutant s/OBJ_FLAGS_32) \& ~0x02u));/OBJ_FLAGS_32) \& ~0x04u));/
 * @mutant s/if ((timer \& 0x8000u) == 0u) {/if (timer != 0u) {/
 * @mutant s/(void)sor2_move_by_speed(self);/(void)0;/
 * @mutant s/const uint32_t holder = sor2_r32(self + OBJ_LINKED);/const uint32_t holder = self + 0x80u;/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(f32 \& ~0x01u));//
 * @mutant s/? STATE_PARTS_32 : STATE_PARTS;/? STATE_PARTS : STATE_PARTS_32;/
 * @mutant s/STATE_PARTS = 0x0Au,/STATE_PARTS = 0x08u,/
 * @mutant s/sor2_w8(self + OBJ_ANIM_END, 0u);/(void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind46_fuse_count_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011C7Au, call, "sor2_kind46_fuse_count_state", 2u)
