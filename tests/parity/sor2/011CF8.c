/*
 * $011CF8 sor2_item_bounce_fuse: the item in A2. Its caller $010AF0
 * reads no register it leaves.
 *
 * @from 20100
 * @every 1
 * @mutant s/ITEM_GRAVITY = 0x4000u/ITEM_GRAVITY = 0x8000u/
 * @mutant s/? STATE_PARTS_32 : STATE_PARTS/? STATE_PARTS : STATE_PARTS_32/
 * @mutant s/| 0x80u));/| 0x40u));/
 * @mutant s/OBJ_SPEED_Y) >> 1)/OBJ_SPEED_Y) >> 2)/
 * @mutant s/OBJ_MOVE_Y) + sor2_r32/OBJ_MOVE_Y) - sor2_r32/
 * @mutant s/if ((timer \& 0x8000u) != 0u)/if (timer == 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_bounce_fuse(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011CF8u, call, "sor2_item_bounce_fuse", 2u)
