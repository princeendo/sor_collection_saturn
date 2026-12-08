/*
 * $00B148 sor2_forward_special_blaze: Blaze's forward special (player
 * state $28 of kind 4), the player in A2, the dispatcher's D3.B (for
 * $004CBE's $0048E6). Its callers ($00B47A, $00B516) read no register it
 * leaves; work RAM and the port writes are compared. No recorded route
 * runs it, so the route forward-special-blaze (Blaze in Stage 1, A with
 * Left or Right held eight times) does; sweeps add the hit-stop and the
 * animation's end.
 *
 * @route forward-special-blaze
 * @every 1
 * @from 1900
 * @sweep FFFC22 0 0 --set8 4A 02 --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --set8 5F 01 --set8 9E 01 --max 32
 * @mutant s/(uint8_t)(n - 1u)/(uint8_t)(n - 2u)/
 * @mutant s/OBJ_FRAME_END) \& 1u) == 0u/OBJ_FRAME_END) \& 2u) == 0u/
 * @mutant s/OBJ_HEALTH) - 8u/OBJ_HEALTH) - 7u/
 * @mutant s/OBJ_STATE, 2u/OBJ_STATE, 4u/
 * @mutant s/OBJ_ANIM) \& 1u/OBJ_ANIM) \& 3u/
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, 0u);$//
 * @mutant s/sor2_w8(self + OBJ_FLAG_9E, 0u);//
 * @mutant s/    sor2_hit_test(self, d3);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_forward_special_blaze(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B148u, call, "sor2_forward_special_blaze", 2u)
