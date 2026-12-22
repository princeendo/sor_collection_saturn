/*
 * $01053E sor1_palette_load: the colours at A6; $010538 goes on from A6.
 *
 * @sweep FFFA01 0 0 --set8 FFFA01 00
 * @mutant s/w >> 12/w >> 11/
 * @mutant s/w \& 0x10u/w \& 0x20u/
 * @mutant s/w \& 0x100u) >> 3/w \& 0x100u) >> 4/
 * @mutant s/w \& 0x0EEEu/w/
 * @mutant s/sor1_w8(0xFFFA01u, 1u);/sor1_w8(0xFFFA01u, 2u);/
 * @mutant s/(src, 0xFFF400u)/(src, 0xFFF480u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_palette_load(in->a[6]) == ref->end.a[6];
}

SOR1_PARITY_ENTRY(0x01053Eu, call, "sor1_palette_load", 0u)
