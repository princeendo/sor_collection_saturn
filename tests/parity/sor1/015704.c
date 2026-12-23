/*
 * $015704 sor1_both_look: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD95C B8 --set8 FFD95D 80 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 FF --set8 FFD989 FF --set8 FFB890 05 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD95C B8 --set8 FFD95D 80 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 02 --set8 FFD989 03 --set8 FFB890 04 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD95C B8 --set8 FFD95D 80 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 00 --set8 FFD989 01 --set8 FFB890 03 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD95C B8 --set8 FFD95D 80 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 FD --set8 FFD989 FD --set8 FFB890 03 --set8 FFB891 00 --setreg A0 FFFFD900
 * @mutant s/\&depth) < 0 ? 2u : 0u/\&depth) > 0 ? 2u : 0u/
 * @mutant s/sor1_r16(object + 0x50u);$/object;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_both_look(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x015704u, call, "sor1_both_look", 0u)
