/*
 * $009C28 sor2_area_setup_009c28 ($0098DC's handler, through $00910C's
 * jump at $009382): the tiles $10E878, $FFFC68 cleared, the sound $0107,
 * the stage title, the scroll locks cleared, then the tail $00A482.
 * Inputs: the caller's D3.B and $00910C's A6 (the area's palette).
 * $00910C's callers read no register it leaves. Work RAM, the sound
 * requests and VDP writes are compared, through the frame waits and the
 * queued DMA.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 15492
 * @mutant s/0x10E878u/0x10E87Au/
 * @mutant s/sor2_sound_request(0x0107u);/sor2_sound_request(0x0108u);/
 * @mutant s/    sor2_w16(FIRST_COLOUR, 0u);/    sor2_w16(FIRST_COLOUR, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009c28((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009C28u, call, "sor2_area_setup_009c28", 0u)
