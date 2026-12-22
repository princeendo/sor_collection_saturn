/*
 * $009E4C sor1_face_target: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 00 --set8 FFB811 FF --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 00 --set8 FFB811 FF --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 FF --set8 FFB811 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 FF --set8 FFB811 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD909 02 --setreg A0 FFFFD900
 * @mutant s/0xFDu) | (left/0xFFu) | (left/
 * @mutant s/(left ? 2u : 0u)/(left ? 0u : 2u)/
 * @mutant s/bool left = (int16_t)sor1_r16(sor1_r16(object + 0x42u) + 0x10u) <= /bool left = (int16_t)sor1_r16(sor1_r16(object + 0x42u) + 0x10u) < /
 * @mutant s/bool left = (int16_t)sor1_r16(sor1_r16/bool left = sor1_r16(sor1_r16/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_face_target(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x009E4Cu, call, "sor1_face_target", 0u)
