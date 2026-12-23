/*
 * $01406E sor1_aim_dash: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C 00 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 03 --set8 FFB891 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFD910 02 --set8 FFD911 00 --set8 FFFF18 00 --set8 FFFF19 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD95C 00 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 03 --set8 FFB891 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFD910 02 --set8 FFD911 00 --set8 FFFF18 00 --set8 FFFF19 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD95C 00 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 03 --set8 FFB891 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFD910 02 --set8 FFD911 00 --set8 FFFF18 00 --set8 FFFF19 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD95C 00 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 03 --set8 FFB891 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFD910 02 --set8 FFD911 00 --set8 FFFF18 00 --set8 FFFF19 03 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD95C 00 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 03 --set8 FFB891 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFD910 02 --set8 FFD911 00 --set8 FFFF18 03 --set8 FFFF19 00 --setreg A0 FFFFD900
 * @mutant s/^    sor1_aim_word(object);$//
 * @mutant s/^    sor1_dash(object);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_aim_dash(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01406Eu, call, "sor1_aim_dash", 0u)
