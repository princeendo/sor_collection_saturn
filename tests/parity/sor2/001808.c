/*
 * $001808 sor2_load_palette: the record in A6. It restores A3; its callers
 * read neither A6 nor D7. Work RAM (the palette buffer and $FFFC4B) is
 * compared.
 *
 * @every 1
 * @mutant s/(uint32_t)head\[1\] + 1u/(uint32_t)head[1]/
 * @mutant s/PALETTE_BUFFER + head\[0\]/PALETTE_BUFFER + head[0] + 2u/
 * @mutant s/sor2_w8(PALETTE_DIRTY, 0xFFu);/sor2_w8(PALETTE_DIRTY, 0x01u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_load_palette(in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x001808u, call, "sor2_load_palette", 6u)
