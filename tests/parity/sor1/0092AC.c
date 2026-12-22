/*
 * $0092AC sor1_off_screen: the object A0; Z clear when it is off the screen.
 *
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 7F --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 01 --set8 FFD929 BF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 01 --set8 FFD929 C0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 FF --set8 FFD929 FF --setreg A0 FFFFD900
 * @mutant s/x >= 0x80u/x > 0x80u/
 * @mutant s/x < 0x1C0u/x <= 0x1C0u/
 * @mutant s/0x0700u/0x0701u/
 * @mutant s/^    return true;/    return false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_off_screen(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0092ACu, call, "sor1_off_screen", 0u)
