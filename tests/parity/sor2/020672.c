/*
 * $020672 sor2_kind32_slide_leap_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01F626 state $38), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @route 1p-brawl
 * @from 155900
 * @every 1
 * @unreplayable
 * @sweep 18 0 11 --set8 18 00 --set8 19 00 --set8 1E 00 --set8 16 00 --set8 17 01
 * @sweep 18 0 11 --set8 18 00 --set8 19 00 --set8 1E 00 --set8 16 00 --set8 17 02
 * @sweep 18 0 11 --set8 18 00 --set8 19 00 --set8 1E 00 --set8 16 00 --set8 17 01 --or8 0F 01
 * @sweep 5E -3 0 --set8 18 00 --set8 19 03 --set8 1E 00 --set8 16 00 --set8 17 02 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 02
 * @sweep AA -2 2 --set8 18 00 --set8 19 08 --set8 1E 00 --set8 16 00 --set8 17 02
 * @mutant s/if ((speed \& 0x80000000u) != 0u) sor2_w32(self + OBJ_SPEED_X, 0u);//
 * @mutant s/sor2_w16(self + OBJ_ANIM_16, 1u);//
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x3000u/
 * @mutant s/sor2_w16(self + OBJ_50, 0x1Cu);/sor2_w16(self + OBJ_50, 0x1Du);/
 * @mutant s/0xFFFD0000u/0xFFFE0000u/
 * @mutant s/if (frame >= 7u)/if (frame >= 8u)/
 * @mutant s/frame >= 2u \&\& frame <= 5u/frame >= 3u \&\& frame <= 5u/
 * @mutant s/(sor2_r8(self + OBJ_FACING) ^ 0x01u)/(sor2_r8(self + OBJ_FACING) ^ 0x00u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_slide_leap_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x020672u, call, "sor2_kind32_slide_leap_state", 2u)
