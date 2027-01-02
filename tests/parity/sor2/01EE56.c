/*
 * $01EE56 sor2_kind48_drop_place: the new object in A0, the dropper in A2,
 * the X offset D0, the height D1 and the animation D2.W. Its caller
 * ($01EE28) reads no register it leaves; work RAM is compared.
 *
 * Japan only, so no USA route runs it: the captures are $01F160's, kind
 * $30's other throw, entered with the same registers except the animation
 * (D5 there), which the sweeps set.
 *
 * @capture-at 01F160
 * @from 126590
 * @every 1
 * @sweep FFFC22 0 0 --set8 0F 32 --setreg D0 200000 --setreg D1 FFAD0000 --setreg D2 3A --max 32
 * @sweep FFFC22 0 0 --set8 0F 33 --setreg D0 200000 --setreg D1 FFAD0000 --setreg D2 3A --max 32
 * @mutant s/sor2_w32(obj + OBJ_Y, sor2_r32(self + OBJ_Y))/sor2_w32(obj + OBJ_Y, sor2_r32(self + OBJ_X))/
 * @mutant s/OBJ_SCREEN_X, sor2_r32(obj + OBJ_X)/OBJ_SCREEN_X, sor2_r32(obj + OBJ_Y)/
 * @mutant s/OBJ_SCREEN_Y, sor2_r32(obj + OBJ_Y)/OBJ_SCREEN_Y, sor2_r32(obj + OBJ_X)/
 * @mutant s/dx = 0u - dx;//
 * @mutant s/anim |= 1u;//
 * @mutant s/OBJ_HEIGHT, height)/OBJ_HEIGHT, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_drop_place(in->a[0], in->a[2], in->d[0], in->d[1], (uint16_t)in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EE56u, call, "sor2_kind48_drop_place", 2u)
