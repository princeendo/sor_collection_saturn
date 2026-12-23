/*
 * $009648 sor1_place_beside: the enemy A0, the distance D1.
 *
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 42 --set8 FFD910 01 --set8 FFD911 01 --set8 FFD942 B8 --set8 FFD943 00 --setreg A0 FFFFD900 --setreg D1 20
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 42 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 B8 --set8 FFD943 00 --setreg A0 FFFFD900 --setreg D1 20
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 42 --set8 FFD910 00 --set8 FFD911 FF --set8 FFD942 B8 --set8 FFD943 00 --setreg A0 FFFFD900 --setreg D1 20
 * @sweep FFFF00 0 0 --set8 FFB810 FF --set8 FFB811 F0 --set8 FFB814 00 --set8 FFB815 42 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 B8 --set8 FFD943 00 --setreg A0 FFFFD900 --setreg D1 20
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 42 --set8 FFD910 FF --set8 FFD911 F0 --set8 FFD942 B8 --set8 FFD943 00 --setreg A0 FFFFD900 --setreg D1 20
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 42 --set8 FFD910 01 --set8 FFD911 01 --set8 FFD942 B8 --set8 FFD943 00 --setreg A0 FFFFD900 --setreg D1 0
 * @mutant s/(int16_t)at < /(int16_t)at <= /
 * @mutant s/(int16_t)at < (int16_t)/at < /
 * @mutant s/at + side : at - side/at - side : at - side/
 * @mutant s/target + 0x14u/target + 0x18u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_place_beside(in->a[0], (uint16_t)in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x009648u, call, "sor1_place_beside", 0u)
