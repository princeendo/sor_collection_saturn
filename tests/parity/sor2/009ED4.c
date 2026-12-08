/*
 * $009ED4 sor2_area_setup_009ed4 ($0098DC's handler, through $00910C's
 * jump at $009382): the tiles $117F98, then the tail $00A482. Inputs:
 * the caller's D3.B and $00910C's A6 (the area's palette). $00910C's
 * callers read no register it leaves. Work RAM, the sound requests and
 * VDP writes are compared, through the frame waits and the queued DMA.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 28295
 * @mutant s/0x117F98u/0x117F9Au/
 * @mutant s/    handler_tiles(0x117F98u);/    (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009ed4((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009ED4u, call, "sor2_area_setup_009ed4", 0u)
