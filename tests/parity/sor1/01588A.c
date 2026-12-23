/*
 * $01588A sor1_boss_animation_face: the boss A0, the animation D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD960 00 --setreg A0 FFFFD900 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD960 FF --setreg A0 FFFFD900 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFD900 56 --set8 FFD960 01 --setreg A0 FFFFD900 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFD960 00 --setreg A0 FFFFD900 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD960 FF --setreg A0 FFFFD900 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD960 00 --setreg A0 FFFFD900 --setreg D0 2
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD960 FF --setreg A0 FFFFD900 --setreg D0 2
 * @mutant s/- 0x55) \* 4)/- 0x56) * 4)/
 * @mutant s/0x60u) != 0u) offset/0x61u) != 0u) offset/
 * @mutant s/offset |= 2u;/offset |= 0u;/
 * @mutant s/offset |= 2u;/offset ^= 2u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_animation_face(in->a[0], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01588Au, call, "sor1_boss_animation_face", 0u)
