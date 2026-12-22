/*
 * $0129F8 sor1_aim_word: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFFF19 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB890 01 --set8 FFB891 21 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFFF19 01 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB890 01 --set8 FFB891 21 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFFF19 02 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB810 01 --set8 FFB811 21 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFF19 00 --set8 FFB800 01 --set8 FFB880 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB890 01 --set8 FFB891 21 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFFF19 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB810 01 --set8 FFB811 21 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFF19 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB890 01 --set8 FFB891 40 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFF19 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 01 --set8 FFB890 01 --set8 FFB891 40 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFF19 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB890 01 --set8 FFB891 41 --set8 FFB892 00 --set8 FFB893 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --setreg A0 FFD900
 * @mutant s/playing < 2u/playing < 1u/
 * @mutant s/playing > 2u/playing > 1u/
 * @mutant s/0xFFB880u) != 1u/0xFFB880u) == 1u/
 * @mutant s/0xFFB800u) == 1u/0xFFB800u) == 2u/
 * @mutant s/(nearer \& 0x80000000u) != 0u/(int32_t)nearer <= 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_aim_word(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0129F8u, call, "sor1_aim_word", 0u)
