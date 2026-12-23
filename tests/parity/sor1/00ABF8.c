/*
 * $00ABF8 sor1_boxes_meet: the object A0, the other A1 and its box D0, the box D1; Z clear when they meet.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 12 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 13 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 00 --set8 FFD911 EE --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 00 --set8 FFD911 ED --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 00 --set8 FFD911 C0 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 22
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 2C --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 2B --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 52 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 53 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 6C --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 6B --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 90 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 91 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 22 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD910 01 --set8 FFD911 09 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD910 01 --set8 FFD911 0A --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD910 00 --set8 FFD911 E9 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 00 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 2 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 01 --set8 FFB819 80 --setreg A0 FFFFD900 --setreg A1 FFFFB800 --setreg D0 1 --setreg D1 1
 * @mutant s/(other_box \* 5u)/(other_box * 4u)/
 * @mutant s/(box \* 5u)/(box * 4u)/
 * @mutant s/== 0x58u/== 0x57u/
 * @mutant s/sor1_data(a + 2u/sor1_data(b + 2u/
 * @mutant s/sor1_data(b + 2u/sor1_data(a + 2u/
 * @mutant s/a + 3u, sor1/a + 0u, sor1/
 * @mutant s/b + 3u);/b + 0u);/
 * @mutant s/sor1_r16(other + 0x18u)/sor1_r16(object + 0x18u)/
 * @mutant s/sor1_r16(other + 0x14u), depths/sor1_r16(object + 0x14u), depths/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_boxes_meet(in->a[0], in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[1]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00ABF8u, call, "sor1_boxes_meet", 0u)
