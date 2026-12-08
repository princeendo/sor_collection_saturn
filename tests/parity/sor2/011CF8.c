/*
 * $011CF8 sor2_item_bounce_fuse: the item in A2. Its caller $010AF0
 * reads no register it leaves. Its tail $011D5C (sor2_item_fuse_go_off;
 * kind $46's states $011C7A and $011CA6 jump into it): the sweeps set the
 * fuse +$4C to 0 so it goes off, with +$32 bit 1 clear and set.
 *
 * @from 20100
 * @every 1
 * @sweep FFFC22 0 0 --set8 4C 00 --set8 4D 00 --set8 32 80 --set8 1E 01 --max 64
 * @sweep FFFC22 0 0 --set8 4C 00 --set8 4D 00 --set8 32 82 --set8 1E 01 --max 64
 * @mutant s/ITEM_GRAVITY = 0x4000u/ITEM_GRAVITY = 0x8000u/
 * @mutant s/? STATE_PARTS_32 : STATE_PARTS/? STATE_PARTS : STATE_PARTS_32/
 * @mutant s/| 0x80u));/| 0x40u));/
 * @mutant s/OBJ_SPEED_Y) >> 1)/OBJ_SPEED_Y) >> 2)/
 * @mutant s/OBJ_MOVE_Y) + sor2_r32/OBJ_MOVE_Y) - sor2_r32/
 * @mutant s/if ((timer \& 0x8000u) != 0u)/if (timer == 0u)/
 * @mutant s/STATE_PARTS = 0x0Au,/STATE_PARTS = 0x08u,/
 * @mutant s/STATE_PARTS_32 = 0x08u,/STATE_PARTS_32 = 0x0Au,/
 * @mutant s/sor2_w8(self + OBJ_ANIM_END, 0u);/(void)0;/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_49, 0u);/(void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_bounce_fuse(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011CF8u, call, "sor2_item_bounce_fuse", 2u)
