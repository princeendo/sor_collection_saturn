/*
 * $016D40 sor1_boss_target: the boss A0; the player A1.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 01 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 70 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 C0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 C1 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 78 --set8 FFB890 00 --set8 FFB891 89 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 77 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 78 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 90 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 90 --set8 FFB890 01 --set8 FFB891 77 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 88 --set8 FFB890 01 --set8 FFB891 70 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 01 --set8 FFB891 40 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 C0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 C1 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 78 --set8 FFB890 00 --set8 FFB891 89 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 77 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 78 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 90 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 90 --set8 FFB890 01 --set8 FFB891 77 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 88 --set8 FFB890 01 --set8 FFB891 70 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 01 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 01 --set8 FFB891 40 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 B0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 C0 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 00 --set8 FFB891 C1 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 78 --set8 FFB890 00 --set8 FFB891 89 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 77 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 78 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 90 --set8 FFB890 00 --set8 FFB891 88 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 90 --set8 FFB890 01 --set8 FFB891 77 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 88 --set8 FFB890 01 --set8 FFB891 70 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB966 00 --set8 FFB964 B8 --set8 FFB965 80 --set8 FFB95D 02 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --set8 FFB890 01 --set8 FFB891 40 --setreg A0 FFFFB900
 * @mutant s/0x66u) != 0u/0x66u) == 0u/
 * @mutant s/playing < 2u/playing < 1u/
 * @mutant s/if (playing == 2u) return two;//
 * @mutant s/to_two < 0x78u) return one/to_two < 0x77u) return one/
 * @mutant s/to_one < 0x78u) return two/to_one < 0x77u) return two/
 * @mutant s/way > 1u/way > 2u/
 * @mutant s/way == 1u/way == 0u/
 * @mutant s/to_two < to_one/to_two <= to_one/
 * @mutant s/return (d \& 0x8000u) != 0u ? (uint16_t)-d : d;/return d;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_boss_target(in->a[0]) & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x016D40u, call, "sor1_boss_target", 0u)
