/*
 * $00A03A sor2_area_setup_00a03a ($0098DC's handler, through $00910C's
 * jump at $009382): the tiles $100000, $FFE7B0-$FFEBAF cleared, $FFFC72
 * cleared, the scroll locks 0 and 1, then the tail $00A482. Inputs: the
 * caller's D3.B and $00910C's A6 (the area's palette). $00910C's callers
 * read no register it leaves. Work RAM, the sound requests and VDP
 * writes are compared, through the frame waits and the queued DMA.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 47980
 * @mutant s/handler_tiles(0x100000u);/handler_tiles(0x100002u);/
 * @mutant s/    locks(0u, 1u);/    locks(0u, 3u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a03a((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A03Au, call, "sor2_area_setup_00a03a", 0u)
