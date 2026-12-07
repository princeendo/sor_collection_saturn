/*
 * $0127EC sor2_kind24_spring_state: the enemy in A2, the dispatcher's
 * D3.B. The dispatcher reads no register it leaves; work RAM is
 * compared. The sweeps take step 0 with and without a candidate player
 * (+$49 bit 7 of both cleared), the animation's end, frame 3 on the
 * ground, a landing, and step 2.
 *
 * @from 75560
 * @every 1
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 4A 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 4A 00 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 4A 00 --or8 1E 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 03 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 03 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 4A 00 --set8 1E 00 --set8 5E FF --set8 5F FF --set8 60 FF --set8 61 FF --set8 AA 00 --set8 AB 00 --set8 AC 80 --set8 AD 00
 * @mutant s/RISE_START = 0xFFFD8000u/RISE_START = 0xFFFE8000u/
 * @mutant s/GRAVITY = 0x00004000u/GRAVITY = 0x00003000u/
 * @mutant s/const uint8_t dirs = t.found ? t.dirs : 0x0Fu;/const uint8_t dirs = t.dirs;/
 * @mutant s/(step != 2u \&\& sor2_r16(self + OBJ_FRAME) == 3u)/(sor2_r16(self + OBJ_FRAME) == 3u)/
 * @mutant s/sor2_r16(self + OBJ_FRAME) == 3u)/sor2_r16(self + OBJ_FRAME) == 2u)/
 * @mutant s/sor2_w16(self + OBJ_STEP, 2u);/sor2_w16(self + OBJ_STEP, 0u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0002u);/sor2_w16(self + OBJ_STATE, 0x0004u);/
 * @mutant s/if (sor2_r32(self + OBJ_HEIGHT) == 0u \&\& sor2_hold_reaction(self)) return;/if (sor2_hold_reaction(self)) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_spring_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0127ECu, call, "sor2_kind24_spring_state", 2u)
