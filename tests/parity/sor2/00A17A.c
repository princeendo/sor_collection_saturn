/*
 * $00A17A sor2_area_setup_00a17a ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $0115, $FFFC68 = $0844, the scroll locks
 * cleared, $FFFC26 cleared and $FFFC1E = $0600, then the tail from
 * $00A48A. Inputs: the caller's D3.B and $00910C's A6 (the area's
 * palette). $00910C's callers read no register it leaves. Work RAM, the
 * sound requests and VDP writes are compared, through the frame waits.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 99889
 * @mutant s/sor2_sound_request(0x0115u);/sor2_sound_request(0x0116u);/
 * @mutant s/0x0844u/0x0846u/
 * @mutant s/sor2_w32(SCROLL_Y, 0x06000000u);/sor2_w32(SCROLL_Y, 0x06010000u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a17a((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A17Au, call, "sor2_area_setup_00a17a", 0u)
