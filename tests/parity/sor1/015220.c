/*
 * $015220 sor1_held_offset: the object A0, the row D0, the way D7. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 00 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 0 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 00 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 0 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 00 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 1 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 00 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 1 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 00 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 2 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 00 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 2 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 01 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 0 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 01 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 0 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 01 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 1 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 01 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 1 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 01 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 2 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 01 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 2 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 02 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 0 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 02 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 0 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 02 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 1 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 02 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 1 --setreg D7 FFFF
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 02 --set8 FFB80A 01 --setreg A0 FFD900 --setreg D0 2 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB850 02 --set8 FFB80A 03 --setreg A0 FFD900 --setreg D0 2 --setreg D7 FFFF
 * @mutant s/row \* 8u/row * 4u/
 * @mutant s/0x0Au) \* 2u/0x0Au) * 1u/
 * @mutant s/way < 0/way <= 1/
 * @mutant s/who + 6u/who + 0u/
 * @mutant s/0x50u) \* 2u/0x50u) * 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_held_offset(in->a[0], (uint16_t)in->d[0], (int16_t)(uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x015220u, call, "sor1_held_offset", 0u)
