/*
 * $00DA6C sor1_behind_target: the object A0; D7 is the answer.
 *
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB809 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB809 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 FF --set8 FFB809 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 FF --set8 FFB809 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 01 --set8 FFB811 01 --set8 FFB809 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 01 --set8 FFB811 01 --set8 FFB809 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 FF --set8 FFB811 F0 --set8 FFB809 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 FF --set8 FFB811 F0 --set8 FFB809 02 --setreg A0 FFFFD900
 * @mutant s/> (int16_t)sor1_r16(target + 0x10u);$/>= (int16_t)sor1_r16(target + 0x10u);/
 * @mutant s/right_of ==/right_of !=/
 * @mutant s/right_of = (int16_t)sor1_r16(object + 0x10u) > (int16_t)/right_of = sor1_r16(object + 0x10u) > /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_behind_target(in->a[0]) == (ref->end.d[7] != 0u);
}

SOR1_PARITY_ENTRY(0x00DA6Cu, call, "sor1_behind_target", 0u)
