/*
 * $0098E8 sor1_target_distance: the object A0; the distance D0.
 *
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 48 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 00 --set8 FFB811 E0 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 38 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 02 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 00 --set8 FFB811 FE --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 10 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 10 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 50 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 12 --set8 FFB813 34 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB816 56 --set8 FFB817 78 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @mutant s/across \* 3u >> 3/across * 2u >> 3/
 * @mutant s/down \* 3u >> 3/down * 2u >> 3/
 * @mutant s/down >= across ?/down < across ?/
 * @mutant s/return (d \& 0x80000000u) != 0u ? 0u - d : d;/return d;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_target_distance(in->a[0]) == ref->end.d[0];
}

SOR1_PARITY_ENTRY(0x0098E8u, call, "sor1_target_distance", 0u)
