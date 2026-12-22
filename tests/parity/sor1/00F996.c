/*
 * $00F996 sor1_side_changed: the object A0; Z clear when it changed.
 *
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 A0 --set8 FFD977 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 A0 --set8 FFD977 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 A1 --set8 FFD977 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 A1 --set8 FFD977 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD977 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD977 01 --setreg A0 FFD900
 * @mutant s/0xA0u);/0xA1u);/
 * @mutant s/middle < (int16_t)/middle <= (int16_t)/
 * @mutant s/0x30u, 0x1000u/0x30u, 0x1100u/
 * @mutant s/return true;$/return false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_side_changed(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00F996u, call, "sor1_side_changed", 0u)
