/*
 * $0096EC sor1_aim: the object A0; Z set when no player is in the game.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00 --set8 FFD910 00 --set8 FFD911 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 01 --set8 FFB891 00 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 01 --set8 FFB891 00 --set8 FFD910 01 --set8 FFD911 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 01 --set8 FFB891 40 --set8 FFD910 01 --set8 FFD911 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 01 --set8 FFB891 41 --set8 FFD910 01 --set8 FFD911 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB810 01 --set8 FFB811 41 --set8 FFB890 01 --set8 FFB891 00 --set8 FFD910 01 --set8 FFD911 20 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB810 00 --set8 FFB811 10 --set8 FFB890 01 --set8 FFB891 00 --set8 FFD910 00 --set8 FFD911 20 --setreg A0 FFD900
 * @mutant s/object) > distance/object) >= distance/
 * @mutant s/0x0402u/0x0400u/
 * @mutant s/return d < 0 ? (int16_t)-d : d/return d/
 * @mutant s/(playing \& 1u)/(playing \& 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_aim(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0096ECu, call, "sor1_aim", 0u)
