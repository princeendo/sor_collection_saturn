/*
 * $009FC6 sor2_area_setup_009fc6 ($0098DC's handler, through $00910C's
 * jump at $009382): the scroll locks cleared, the tiles $106AE0, the
 * sound $0111, the stage title, $FFFC68 cleared, then the tail $00A482.
 * Inputs: the caller's D3.B and $00910C's A6 (the area's palette).
 * $00910C's callers read no register it leaves. Work RAM, the sound
 * requests and VDP writes are compared, through the frame waits and the
 * queued DMA.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 44168
 * @mutant s/0x106AE0u/0x106AE2u/
 * @mutant s/sor2_sound_request(0x0111u);/sor2_sound_request(0x0112u);/
 * @mutant s/    sor2_w16(FIRST_COLOUR, 0u);/    sor2_w16(FIRST_COLOUR, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009fc6((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009FC6u, call, "sor2_area_setup_009fc6", 0u)
