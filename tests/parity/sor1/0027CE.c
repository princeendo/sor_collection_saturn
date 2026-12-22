/*
 * $0027CE sor1_blocked_ahead: the player A0; Z clear when one is.
 *
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 00 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 01 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 01 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 01 --set8 FFB93A 01 --set8 FFB910 00 --set8 FFB911 F0 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 21 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 01 --set8 FFB93A 01 --set8 FFB910 00 --set8 FFB911 E0 --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 01 --set8 FFB93A 01 --set8 FFB910 00 --set8 FFB911 DF --set8 FFB914 00 --set8 FFB915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 56 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 57 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 2A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFB93A 01 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 29 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFDABA 01 --set8 FFDA90 01 --set8 FFDA91 10 --set8 FFDA94 00 --set8 FFDA95 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB830 00 --set8 FFDB3A 01 --set8 FFDB10 01 --set8 FFDB11 10 --set8 FFDB14 00 --set8 FFDB15 40 --setreg A0 FFFFB800
 * @mutant s/i < 68u/i < 67u/
 * @mutant s/i < 68u/i < 69u/
 * @mutant s/left != (x >= at)/left != (x > at)/
 * @mutant s/at - 0x18u/at - 0x17u/
 * @mutant s/at + 0x18u/at + 0x17u/
 * @mutant s/depth - 0x0Au/depth - 0x09u/
 * @mutant s/depth + 0x0Au/depth + 0x09u/
 * @mutant s/0x3Au) \& 1u) == 0u) continue/0x3Au) \& 1u) != 0u) continue/
 * @mutant s/if (left != (x >= at)) continue;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_blocked_ahead(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0027CEu, call, "sor1_blocked_ahead", 0u)
