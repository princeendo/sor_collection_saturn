/*
 * $011B12 sor1_stage_music: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA43 00 --set8 FFFA05 40 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFA43 00 --set8 FFFA05 40 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFA43 01 --set8 FFFA05 40 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFA43 00 --set8 FFFA05 00 --set8 FFFF02 00 --set8 FFFF03 03
 * @mutant s/stage == 7u/stage == 6u/
 * @mutant s/0x011B44u + stage/0x011B44u/
 * @mutant s/\& 0x40u) == 0u/\& 0x40u) != 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_stage_music();
    return true;
}

SOR1_PARITY_ENTRY(0x011B12u, call, "sor1_stage_music", 0u)
