/*
 * $0112C0 sor1_picture_start: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFA0C 09 --set8 FFFB1A 00 --set8 FFFB1B 04
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA0C 09 --set8 FFFB1A 00 --set8 FFFB1B 04
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFA0C 09 --set8 FFFB1A 00 --set8 FFFB1B 04
 * @mutant s/!= 2u) {/!= 3u) {/
 * @mutant s/0xFFFA0Cu, 0u/0xFFFA0Cu, 2u/
 * @mutant s/0xFFFA0Cu, 1u/0xFFFA0Cu, 2u/
 * @mutant s/0x0505u/0x0504u/
 * @mutant s/0xFFFB1Au, 0u/0xFFFB1Au, 1u/
 * @mutant s/0xFF8000u, 0u/0xFF8000u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    (void)ref;
    sor1_picture_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0112C0u, call, "sor1_picture_start", 0u)
