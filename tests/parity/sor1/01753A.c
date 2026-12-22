/*
 * $01753A sor1_goes_for: the object A0; the player A1.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 01 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 01 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 01 --set8 FFB811 30 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 E0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 00 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 01 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 01 --set8 FFD978 01 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 01 --set8 FFD978 00 --set8 FFD94B 01 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 01 --set8 FFD978 01 --set8 FFD94B FE --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 02 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 02 --set8 FFD978 01 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 02 --set8 FFD978 00 --set8 FFD94B 01 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 02 --set8 FFD978 01 --set8 FFD94B FE --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 03 --set8 FFD978 00 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 03 --set8 FFD978 01 --set8 FFD94B 00 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 03 --set8 FFD978 00 --set8 FFD94B 01 --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFD95D 03 --set8 FFD978 01 --set8 FFD94B FE --set8 FFD974 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD966 00 --set8 FFD972 C0 --set8 FFD973 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFB810 00 --set8 FFB811 F0 --set8 FFB890 01 --set8 FFB891 20 --setreg A0 FFD900
 * @mutant s/playing > 2u/playing > 3u/
 * @mutant s/playing == 2u;/playing == 1u;/
 * @mutant s/0x4Bu) \& 1u/0x4Bu) \& 2u/
 * @mutant s/0x78u) ^ 1u/0x78u) ^ 2u/
 * @mutant s/>= x_far(0xFFB800u/> x_far(0xFFB800u/
 * @mutant s/== (kind == 1u)/== (kind == 2u)/
 * @mutant s/flags | 1u/flags/
 * @mutant s/(flags \& 1u) != 0u/(flags \& 1u) == 9u/
 * @mutant s/0x66u) != 0u/0x66u) == 9u/
 * @mutant s/? (uint16_t)-d : d/? d : d/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_goes_for(in->a[0]) == (ref->end.a[1] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x01753Au, call, "sor1_goes_for", 0u)
