/*
 * $017A6E sor1_boss_sway: the boss A0; of D7 the high byte. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB96B 00 --setreg A0 FFFFB900 --setreg D7 0000
 * @sweep FFFF00 0 0 --set8 FFB96B 00 --setreg A0 FFFFB900 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFB96B 1E --setreg A0 FFFFB900 --setreg D7 0000
 * @sweep FFFF00 0 0 --set8 FFB96B 1E --setreg A0 FFFFB900 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFB96B 1F --setreg A0 FFFFB900 --setreg D7 0000
 * @sweep FFFF00 0 0 --set8 FFB96B 1F --setreg A0 FFFFB900 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFB96B 3E --setreg A0 FFFFB900 --setreg D7 0000
 * @sweep FFFF00 0 0 --set8 FFB96B 3E --setreg A0 FFFFB900 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFB96B 3F --setreg A0 FFFFB900 --setreg D7 0000
 * @sweep FFFF00 0 0 --set8 FFB96B 3F --setreg A0 FFFFB900 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFB96B 40 --setreg A0 FFFFB900 --setreg D7 0000
 * @sweep FFFF00 0 0 --set8 FFB96B 40 --setreg A0 FFFFB900 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFB96B FF --setreg A0 FFFFB900 --setreg D7 0000
 * @sweep FFFF00 0 0 --set8 FFB96B FF --setreg A0 FFFFB900 --setreg D7 FFFF
 * @mutant s/frames >= 0x40u) count/frames >= 0x41u) count/
 * @mutant s/frames >= 0x20u/frames >= 0x21u/
 * @mutant s/frames < 0x40u ?/frames < 0x3Fu ?/
 * @mutant s/(above \& 0xFF00u) | //
 * @mutant s/0xFFFF0000u : 0x00010000u/0xFFFE0000u : 0x00010000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_sway(in->a[0], (uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x017A6Eu, call, "sor1_boss_sway", 0u)
