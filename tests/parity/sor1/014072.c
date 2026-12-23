/*
 * $014072 sor1_dash: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 10 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --set8 FFD901 11 --set8 FFFF18 00 --set8 FFFF19 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 03 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 02 --set8 FFD901 11 --set8 FFFF18 00 --set8 FFFF19 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 02 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --set8 FFD901 11 --set8 FFFF18 00 --set8 FFFF19 01 --setreg A0 FFFFD900
 * @mutant s/object + 1u) | 0x0Cu/object + 1u) | 0x08u/
 * @mutant s/object + 0x1Cu, 0x00080000u/object + 0x1Cu, 0x00070000u/
 * @mutant s/object + 0x20u, 0x00080000u/object + 0x20u, 0x00070000u/
 * @mutant s/^    sor1_toward(object);$//
 * @mutant s/object, 0x225Cu, 0u/object, 0x225Du, 0u/
 * @mutant s/object, 0x225Cu, 0u/object, 0x225Cu, 2u/
 * @mutant s/^    sor1_aim_turn(object);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_dash(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x014072u, call, "sor1_dash", 0u)
