/*
 * $01BEF8 sor2_kind16_launch_item: the item in A0 that the enemy in A2
 * throws, from $01BE08 ($01BE92, $01BEC8, $01BEF0), which reads no
 * register it leaves; work RAM is compared.
 *
 * @from 98800
 * @every 1
 * @sweep FFFC22 0 0 --or8 0A 60
 * @sweep FFFC22 0 0 --or8 0F 01
 * @sweep FFFC22 0 0 --set8 0F 00
 * @mutant s/ITEM_KIND = 0x16u/ITEM_KIND = 0x18u/
 * @mutant s/\& 0x9FFFu/\& 0xFFFFu/
 * @mutant s/0xFFE80000u/0xFFE00000u/
 * @mutant s/ITEM_ANIM = 0x40u/ITEM_ANIM = 0x42u/
 * @mutant s/sor2_w8(obj + OBJ_TIMER_52, 0x3Cu);/sor2_w8(obj + OBJ_TIMER_52, 0x3Du);/
 * @mutant s/sor2_w32(obj + OBJ_OFFSET_X, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind16_launch_item(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BEF8u, call, "sor2_kind16_launch_item", 2u)
