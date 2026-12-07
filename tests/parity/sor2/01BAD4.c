/*
 * $01BAD4 sor2_kind22_throw: the enemy in A2, the dispatcher's D3.B (for
 * $004FB2). The dispatcher reads no register it leaves; work RAM and the
 * sound request's writes are compared.
 *
 * The sweeps: the throw (+$16 = 1, frame 3) facing as it was and right
 * (+$0F bit 0; +$0F is the animation's low byte, so it is only ORed), at
 * and before the animation's end; +$16 or the frame off by one.
 *
 * @route 1p-brawl
 * @every 1
 * @from 91800
 * @sweep FFFC22 0 0 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --set8 1E 00
 * @sweep FFFC22 0 0 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --set8 1E 00 --or8 0F 01
 * @sweep FFFC22 0 0 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --or8 1E 01
 * @sweep 18 -2 2 --set8 16 00 --set8 17 01 --set8 1E 00
 * @sweep 16 -2 2 --set8 18 00 --set8 19 03 --set8 1E 00
 * @mutant s/OBJ_FACING) \& 0x01u) != 0u)/OBJ_FACING) \& 0x01u) == 0u)/
 * @mutant s/OBJ_FRAME) == 3u)/OBJ_FRAME) == 2u)/
 * @mutant s/OBJ_16) == 1u/OBJ_16) == 0u/
 * @mutant s/THROWN_KIND = 0x16u/THROWN_KIND = 0x14u/
 * @mutant s/THROWN_STATE = 0x22u/THROWN_STATE = 0x20u/
 * @mutant s/\& 0x9FFFu)/\& 0xBFFFu)/
 * @mutant s/0xFFCA0000u, 0xFFC50000u/0xFFCA0000u, 0xFFC60000u/
 * @mutant s/self, 0x40u)/self, 0x42u)/
 * @mutant s/OBJ_ATTACK_Z, 0x10u)/OBJ_ATTACK_Z, 0x12u)/
 * @mutant s/OBJ_SPEED_X, 0xFFF80000u)/OBJ_SPEED_X, 0xFFF90000u)/
 * @mutant s/OBJ_TIMER_52, 0x3Cu)/OBJ_TIMER_52, 0x3Au)/
 * @mutant s/THROW_SOUND = 0x0424u/THROW_SOUND = 0x0425u/
 * @mutant s/sor2_w32(obj + OBJ_POS_X, sor2_r32(obj + OBJ_POS_X) + off);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_throw(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BAD4u, call, "sor2_kind22_throw", 2u)
