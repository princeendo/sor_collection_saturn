/*
 * $016542 sor1_boss_score: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD970 B8 --set8 FFD971 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD970 B8 --set8 FFD971 80 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 56 --set8 FFD970 B8 --set8 FFD971 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 56 --set8 FFD970 B8 --set8 FFD971 80 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFD970 B8 --set8 FFD971 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFD970 B8 --set8 FFD971 80 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD970 B8 --set8 FFD971 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFD970 B8 --set8 FFD971 80 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 01 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 02 --set8 FFFF13 00 --setreg A0 FFFFD900
 * @mutant s/- 0x55u), 1u)/- 0x56u), 1u)/
 * @mutant s/== 0xB800u ? 0xFFFF0Cu/== 0xB880u ? 0xFFFF0Cu/
 * @mutant s/: 0xFFFF14u, entry/: 0xFFFF0Cu, entry/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_score(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x016542u, call, "sor1_boss_score", 0u)
