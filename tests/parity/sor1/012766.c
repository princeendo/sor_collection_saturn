/*
 * $012766 sor1_marks_clear: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF4A FF --set8 FFFF56 FF --set8 FFFF62 FF --set8 FFFF6E FF --set8 FFFF7A FF --set8 FFFF86 FF --set8 FFFF92 FF --set8 FFFF9E FF --set8 FFFFAA FF --set8 FFFFB6 FF --set8 FFFFC2 FF --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF4A FF --set8 FFFF56 FF --set8 FFFF62 FF --set8 FFFF6E FF --set8 FFFF7A FF --set8 FFFF86 FF --set8 FFFF92 FF --set8 FFFF9E FF --set8 FFFFAA FF --set8 FFFFB6 FF --set8 FFFFC2 FF --setreg A0 FFFFB880
 * @mutant s/0x7Fu : 0xBFu/0x7Fu : 0xDFu/
 * @mutant s/0x7Fu : 0xBFu/0x3Fu : 0xBFu/
 * @mutant s/i < 10u/i < 9u/
 * @mutant s/i < 10u/i < 11u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_marks_clear(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x012766u, call, "sor1_marks_clear", 0u)
