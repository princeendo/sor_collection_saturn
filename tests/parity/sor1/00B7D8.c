/*
 * $00B7D8 sor1_palette_line_clear: the line D0. No result.
 *
 * @sweep FFFF00 0 0  --setreg D0 0
 * @sweep FFFF00 0 0  --setreg D0 1
 * @sweep FFFF00 0 0  --setreg D0 2
 * @sweep FFFF00 0 0  --setreg D0 3
 * @sweep FFFF00 0 0 --set8 FFF400 0E --set8 FFF401 0E --set8 FFF480 0E --set8 FFF481 0E --setreg D0 0
 * @mutant s/A01u, 1u);/A01u, 2u);/
 * @mutant s/n, 0u);/n, 1u);/
 * @mutant s/x80u, 0u);/x80u, 1u);/
 * @mutant s/00u + (ui/00u - (ui/
 * @mutant s/own + 0x8/own - 0x8/
 * @mutant s/^    sor1_w8(0xFFFA01u, 1u);$//
 * @mutant s/^    sor1_fill32(shown, 0u);$//
 * @mutant s/^    sor1_fill32(shown + 0x80u, 0u);$//
 * @mutant s/ = 0xFFF400u + / = 0xFFF402u + /
 * @mutant s/w8(0xFFFA01u, 1/w8(0xFFFA03u, 1/
 * @mutant s/ + 0x80u, 0/ + 0x82u, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_palette_line_clear((uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B7D8u, call, "sor1_palette_line_clear", 0u)
