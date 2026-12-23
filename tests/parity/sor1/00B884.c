/*
 * $00B884 sor1_palette_level: the line D0, the level D4, the skip mask D5. No result:
 * the callers have D0 and D4 saved, and D5 is 0 after.
 *
 * @sweep FFFF00 0 0 --setreg D0 1 --setreg D4 FFFF --setreg D5 0 --set8 FFF420 0E --set8 FFF421 EE --set8 FFF4A0 00 --set8 FFF4A1 00
 * @mutant s/part <= 0) part = 0/part < -99) part = 0/
 * @mutant s/level >= 0 \&\& part/part/
 * @mutant s/skip \& 1u/skip \& 2u/
 * @mutant s/part = most;/part = most + 1;/
 * @mutant s/shown + 0x80u/shown + 0x82u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_palette_level(in->d[0], (int16_t)in->d[4], (uint16_t)in->d[5]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B884u, call, "sor1_palette_level", 0u)
