/*
 * $009654 sor1_place_by_target: the enemy A0; the X in D0, kept when the target is not in play.
 *
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 02 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 5F --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 FF --set8 FFD969 C0 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 FF --set8 FFD969 BF --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 01 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 80 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFFFD900 --setreg D0 1234
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB800 01 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB810 01 --set8 FFB811 00 --set8 FFD968 00 --set8 FFD969 10 --set8 FFD966 00 --set8 FFD967 20 --set8 FFD910 00 --set8 FFD911 FF --setreg A0 FFFFD900 --setreg D0 1234
 * @mutant s/(target) != 1u/(target) == 0u/
 * @mutant s/to < 0x70u/to <= 0x70u/
 * @mutant s/to < 0x70u/(int16_t)to < 0x70/
 * @mutant s/(depth - reach)/(depth)/
 * @mutant s/(int16_t)at < (int16_t)/at < /
 * @mutant s/(int16_t)at < /(int16_t)at <= /
 * @mutant s/at + side : at - side/at + side : at/
 * @mutant s/0x0100u);$/0x0200u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t x = (uint16_t)in->d[0];
    sor1_place_by_target(in->a[0], &x);
    return x == (ref->end.d[0] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x009654u, call, "sor1_place_by_target", 0u)
