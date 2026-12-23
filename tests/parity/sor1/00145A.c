/*
 * $00145A sor1_options_stage: the palette to add D4. No result. No route shows the line: captured at the first line.
 *
 * @capture-at $0011D4
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --setreg D4 2000
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --setreg D4 2000
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --setreg D4 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --setreg D4 2000
 * @mutant s/0x1Cu + add/0x1Bu + add/
 * @mutant s/ + add), 2u/), 2u/
 * @mutant s/0x4BA40003u/0x4AA40003u/
 * @mutant s/(0xFFFF02u), add/(0xFFFF04u), add/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_options_stage((uint16_t)in->d[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x00145Au, call, "sor1_options_stage", 0u)
