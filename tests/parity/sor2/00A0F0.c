/*
 * $00A0F0 sor2_area_setup_00a0f0 ($0098DC's handler, through $00910C's
 * jump at $009382): the tiles $1005B8, $FFE7B0-$FFEBAF cleared, $FFFC72
 * cleared, the scroll locks 0 and 1, the sound $011A, the stage title,
 * $FFFC68 cleared, then the tail $00A482. Inputs: the caller's D3.B and
 * $00910C's A6 (the area's palette). $00910C's callers read no register
 * it leaves. Work RAM, the sound requests and VDP writes are compared,
 * through the frame waits and the queued DMA.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 92756
 * @mutant s/0x1005B8u/0x1005BAu/
 * @mutant s/sor2_sound_request(0x011Au);/sor2_sound_request(0x011Bu);/
 * @mutant s/    locks(0u, 1u);/    locks(0u, 3u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a0f0((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A0F0u, call, "sor2_area_setup_00a0f0", 0u)
