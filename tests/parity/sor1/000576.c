/*
 * $000576 sor1_stage_palette: no argument; the address A3.
 *
 * @mutant s/0xFFFF02u) \* 6u/0xFFFF02u) * 3u/
 * @mutant s/0xFFFA6Au, 0x0Fu/0xFFFA6Au, 0x0Eu/
 * @mutant s/return entry + 4u/return entry + 2u/
 * @mutant s/^    sor1_palette_load(.*$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    return sor1_stage_palette() == ref->end.a[3];
}

SOR1_PARITY_ENTRY(0x000576u, call, "sor1_stage_palette", 0u)
