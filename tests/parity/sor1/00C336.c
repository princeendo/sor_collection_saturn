/*
 * $00C336 sor1_story_map_next: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD958 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 03 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 05 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD958 07 --setreg A0 FFFFD900
 * @mutant s/0x00C356u + index/0x00C357u + index/
 * @mutant s/0x00C35Eu + index \* 2u/0x00C35Eu + index/
 * @mutant s/0x800000u/0x1000000u/
 * @mutant s/index + 1u));/index + 2u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_map_next(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C336u, call, "sor1_story_map_next", 0u)
