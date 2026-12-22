/*
 * $0162A4 sor1_note_state: the object A0, the player's state D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD979 00 --setreg A0 FFD900 --setreg D0 15
 * @sweep FFFF00 0 0 --set8 FFD979 00 --setreg A0 FFD900 --setreg D0 16
 * @sweep FFFF00 0 0 --set8 FFD979 00 --setreg A0 FFD900 --setreg D0 17
 * @sweep FFFF00 0 0 --set8 FFD979 00 --setreg A0 FFD900 --setreg D0 42
 * @sweep FFFF00 0 0 --set8 FFD979 00 --setreg A0 FFD900 --setreg D0 43
 * @sweep FFFF00 0 0 --set8 FFD979 00 --setreg A0 FFD900 --setreg D0 44
 * @mutant s/state == 0x16u/state == 0x15u/
 * @mutant s/state == 0x17u/state == 0x15u/
 * @mutant s/state == 0x42u/state == 0x44u/
 * @mutant s/state == 0x43u/state == 0x44u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_note_state(in->a[0], (uint8_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0162A4u, call, "sor1_note_state", 0u)
