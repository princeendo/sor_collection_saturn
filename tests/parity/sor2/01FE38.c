/*
 * $01FE38 sor2_kind32_leap: the enemy in A2, from kind $32's state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @from 124780
 * @every 1
 * @sweep 1E 0 0 --set8 1E 01
 * @sweep 18 0 0 --set8 18 00 --set8 19 05 --set8 16 00 --set8 17 01
 * @sweep 18 0 0 --set8 18 00 --set8 19 05 --set8 16 00 --set8 17 01 --set8 1E 01 --set8 0F 00
 * @sweep 18 0 0 --set8 18 00 --set8 19 04 --set8 5E 00
 * @mutant s/frame == 4u || frame == 3u/frame == 4u/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x5000u/
 * @mutant s/if ((height \& 0x80000000u) == 0u) {/if ((height \& 0x80000000u) != 0u) {/
 * @mutant s/SOUND_LAND = 0x0422u/SOUND_LAND = 0x0423u/
 * @mutant s/frame == 5u/frame == 6u/
 * @mutant s/0xFFF90000u/0xFFFA0000u/
 * @mutant s/LEAP_X, 0x00010000u)/LEAP_X, 0x00020000u)/
 * @mutant s/if ((sor2_r8(self + OBJ_ANIM_DONE) \& 1u) != 0u) stand(self);/if ((sor2_r8(self + OBJ_ANIM_DONE) \& 1u) != 0u) {}/
 * @mutant s/OBJ_TIMER, 0x0Au)/OBJ_TIMER, 0x0Bu)/
 * @mutant s/clear8(self + OBJ_FLAGS_DE, 0x01u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_leap(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FE38u, call, "sor2_kind32_leap", 2u)
