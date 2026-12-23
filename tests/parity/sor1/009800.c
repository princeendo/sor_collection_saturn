/*
 * $009800 sor1_go_by_target: the object A0, the pixels beyond D3, the speed D6.
 *
 * @sweep FFFF00 0 0 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg D3 0030 --setreg D6 0300
 * @sweep FFFF00 0 0 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg D3 0030 --setreg D6 0300
 * @sweep FFFF00 0 0 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg D3 0030 --setreg D6 0300
 * @sweep FFFF00 0 0 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg D3 0030 --setreg D6 0300
 * @sweep FFFF00 0 0 --set8 FFD909 01 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg D3 0030 --setreg D6 0300
 * @sweep FFFF00 0 0 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg D3 FFF0 --setreg D6 0300
 * @sweep FFFF00 0 0 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg D3 0030 --setreg D6 0480
 * @mutant s/\& 2u) == 0u) beyond/\& 3u) == 0u) beyond/
 * @mutant s/\& 2u) == 0u) beyond/\& 2u) != 0u) beyond/
 * @mutant s/(target + 0x10u) + beyond)/(target + 0x10u))/
 * @mutant s/object + 0x20u, speed_z/object + 0x20u, speed_x/
 * @mutant s/sor1_r16(target + 0x14u), sor1_r16(object + 0x10u)/sor1_r16(target + 0x18u), sor1_r16(object + 0x10u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_go_by_target(in->a[0], (uint16_t)in->d[3], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x009800u, call, "sor1_go_by_target", 0u)
