/*
 * $009AEE sor2_area_setup_009aee ($0098DC's handler, through $00910C's
 * jump at $009382): $FFE7B0-$FFEBAF cleared, the scroll locks 0 and $FF,
 * the tiles $10ED68, the sound $0107, $FFFC72 cleared, then the tail
 * $00A482. Inputs: the caller's D3.B and $00910C's A6 (the area's
 * palette). $00910C's callers read no register it leaves. Work RAM, the
 * sound requests and VDP writes are compared, through the frame waits
 * and the queued DMA.
 *
 * Dropped mutant: clearing 255 longs instead of 256 is not rejected,
 * not even with a sweep that sets $FFEBAF first: the replay to the
 * return (through the tail's frames) leaves $FFEBAC-$FFEBAF the same
 * either way.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 22815
 * @mutant s/0x10ED68u/0x10ED6Au/
 * @mutant s/    locks(0u, 0xFFu);/    locks(0u, 0x7Fu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009aee((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009AEEu, call, "sor2_area_setup_009aee", 0u)
