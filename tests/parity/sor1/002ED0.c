/*
 * $002ED0 sor1_state_toward: the player A0, the state D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 00 --setreg D0 5A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB810 00 --set8 FFB811 FF --set8 FFB910 01 --set8 FFB911 00 --setreg D0 5A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB810 01 --set8 FFB811 01 --set8 FFB910 01 --set8 FFB911 00 --setreg D0 5A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB810 80 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 00 --setreg D0 5A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB87E 00 --set8 FFB87F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 00 --setreg D0 5A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB87E 00 --set8 FFB87F 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 00 --setreg D0 5A --setreg A0 FFFFB800
 * @mutant /sor1_state_toward(uint32_t player/,/^}/s/>= sor1/> sor1/
 * @mutant /sor1_state_toward(uint32_t player/,/^}/s/other != 0u &&/other == 0u ||/
 * @mutant /sor1_state_toward(uint32_t player/,/^}/s/state++/state--/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_toward(in->a[0], (uint8_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002ED0u, call, "sor1_state_toward", 0u)
