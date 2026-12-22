/*
 * $010538 sor1_palette_full: the colours at A6. No result.
 *
 * @mutant s/0xFFF480u/0xFFF400u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_palette_full(in->a[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x010538u, call, "sor1_palette_full", 0u)
