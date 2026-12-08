/*
 * $00A1AA sor2_area_setup_00a1aa ($0098DC's handler, through $00910C's
 * jump at $009382): the tiles $100B20, the scroll locks cleared, $FFFC68
 * = $0CA8, the sound $010A, the stage title, then the tail $00A482.
 * Inputs: the caller's D3.B and $00910C's A6 (the area's palette).
 * $00910C's callers read no register it leaves. Work RAM, the sound
 * requests and VDP writes are compared, through the frame waits and the
 * queued DMA.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 112864
 * @mutant s/0x100B20u/0x100B22u/
 * @mutant s/0x0CA8u/0x0CAAu/
 * @mutant s/sor2_sound_request(0x010Au);/sor2_sound_request(0x010Bu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a1aa((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A1AAu, call, "sor2_area_setup_00a1aa", 0u)
