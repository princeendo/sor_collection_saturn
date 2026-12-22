/*
 * $0112F2 sor1_stage_sounds: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFA55 00 --set8 FFFB50 01 --set8 FFFB51 05
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFA55 02 --set8 FFFB50 01 --set8 FFFB51 05
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFA55 02 --set8 FFFB50 02 --set8 FFFB51 05
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFB50 00 --set8 FFFB51 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFB50 00 --set8 FFFB51 02
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFB50 00 --set8 FFFB51 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFA55 01 --set8 FFFB50 00 --set8 FFFB51 01
 * @mutant s/0xC3u/0xC4u/
 * @mutant s/0xCCu/0xCDu/
 * @mutant s/: 0x0300u/: 0x0301u/
 * @mutant s/sor1_r8(0xFFFA55u) - 1u/sor1_r8(0xFFFA55u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_stage_sounds();
    return true;
}

SOR1_PARITY_ENTRY(0x0112F2u, call, "sor1_stage_sounds", 0u)
