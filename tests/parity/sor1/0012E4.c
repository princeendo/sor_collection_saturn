/*
 * $0012E4 sor1_options_level: the palette to set D4. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 00 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 00 --setreg D4 2000
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D4 2000
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg D4 2000
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg D4 2000
 * @mutant s/from++ | add/from++/
 * @mutant s/0x0012FEu/0x0012FFu/
 * @mutant s/ \* 7), 7u/ * 6), 7u/
 * @mutant s/0x44A40003u, 7u/0x44A40003u, 6u/
 * @mutant s/0x44A40003u/0x45A40003u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_options_level((uint16_t)in->d[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x0012E4u, call, "sor1_options_level", 0u)
