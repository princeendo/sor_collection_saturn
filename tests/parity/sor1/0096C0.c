/*
 * $0096C0 sor1_animation_face: the object A0, the animation D0; Z clear when it faces left.
 *
 * @sweep FFFF00 0 0 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFB810 7F --set8 FFB811 FF --set8 FFB890 7F --set8 FFB891 FF
 * @sweep FFFF00 0 0 --set8 FFB810 FF --set8 FFB811 F0 --set8 FFB890 FF --set8 FFB891 F0
 * @sweep FFFF00 0 0 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00 --setreg D0 2
 * @sweep FFFF00 0 0 --set8 FFB810 7F --set8 FFB811 FF --set8 FFB890 7F --set8 FFB891 FF --setreg D0 2
 * @mutant s/(int16_t)sor1_r16(object + 0x10u);$/(int16_t)(sor1_r16(object + 0x10u) + 0x1000);/
 * @mutant s/offset | 2u : /offset : /
 * @mutant s/(offset \& ~2u)/(offset)/
 * @mutant s/^    return left;$/    return !left;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_animation_face(in->a[0], (uint16_t)in->d[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0096C0u, call, "sor1_animation_face", 0u)
