/*
 * $012A78 sor1_aim_far: the object A0, the distances D0 (X) and its high word (depth); D7's bits and D0's low word.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD914 00 --set8 FFD915 40 --setreg A0 FFD900 --setreg D0 00100050
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 00 --set8 FFD911 D0 --set8 FFD914 00 --set8 FFD915 30 --setreg A0 FFD900 --setreg D0 00100050
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 00 --set8 FFD911 D1 --set8 FFD914 00 --set8 FFD915 31 --setreg A0 FFD900 --setreg D0 00100050
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 01 --set8 FFD911 70 --set8 FFD914 00 --set8 FFD915 50 --setreg A0 FFD900 --setreg D0 00100050
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 01 --set8 FFD911 71 --set8 FFD914 00 --set8 FFD915 50 --setreg A0 FFD900 --setreg D0 00100050
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 01 --set8 FFD911 6F --set8 FFD914 00 --set8 FFD915 4F --setreg A0 FFD900 --setreg D0 00100050
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD914 80 --set8 FFD915 40 --setreg A0 FFD900 --setreg D0 00100050
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 81 --set8 FFD911 20 --set8 FFD914 00 --set8 FFD915 40 --setreg A0 FFD900 --setreg D0 00100050
 * @mutant s/< 0x8000u ? 1u/<= 0x8000u ? 2u/
 * @mutant s/< 0x8000u ? 2u/< 0x8000u ? 1u/
 * @mutant s/(far_depth - depth)/(far_depth - depth - 1u)/
 * @mutant s/(\*far_x - x)/(*far_x - x - 1u)/
 * @mutant s/? (uint16_t)-d : d/? d : d/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t x;
    return sor1_aim_far(in->a[0], (uint16_t)in->d[0], (uint16_t)(in->d[0] >> 16), &x) == (ref->end.d[7] & 0xFFFFu) && x == (ref->end.d[0] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x012A78u, call, "sor1_aim_far", 0u)
