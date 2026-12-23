/*
 * $001370 sor1_options_buttons: the palette to set D4. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFFC8 00 --set8 FFFFC9 00 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFFC8 00 --set8 FFFFC9 00 --setreg D4 2000
 * @sweep FFFF00 0 0 --set8 FFFFC8 00 --set8 FFFFC9 01 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFFC8 00 --set8 FFFFC9 01 --setreg D4 2000
 * @sweep FFFF00 0 0 --set8 FFFFC8 00 --set8 FFFFC9 02 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFFC8 00 --set8 FFFFC9 02 --setreg D4 2000
 * @mutant s/command += 0x800000u/command += 0x400000u/
 * @mutant s/from++ | add/from++/
 * @mutant s/0x01C9FCu/0x01C9FDu/
 * @mutant s/ \* 80), 80u/ * 79), 80u/
 * @mutant s/0x45A40003u, 16u/0x45A40003u, 15u/
 * @mutant s/16u, 5u/16u, 4u/
 * @mutant s/0x45A40003u/0x44A40003u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_options_buttons((uint16_t)in->d[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x001370u, call, "sor1_options_buttons", 0u)
