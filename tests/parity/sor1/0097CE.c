/*
 * $0097CE sor1_on_screen: the object A0; Z clear when it is.
 *
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 7F --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 01 --set8 FFD929 BF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 01 --set8 FFD929 C0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 FF --set8 FFD929 FF --setreg A0 FFFFD900
 * @mutant s/x >= 0x80u/x > 0x80u/
 * @mutant s/x < 0x1C0u/x <= 0x1C0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_on_screen(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0097CEu, call, "sor1_on_screen", 0u)
