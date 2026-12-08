/*
 * $009F2A sor2_area_setup_009f2a ($0098DC's handler, through $00910C's
 * jump at $009382). Inputs: the caller's D3.B, $00910C's A6 (the area's
 * palette) and D2, which the handler writes to $FF9800 512 times.
 * $00910C's callers read no register it leaves. Work RAM, the sound
 * requests and VDP writes are compared, through the frame waits and the
 * queued DMA.
 *
 * D2 is $00910C's (sor2_area_setup passes it): its low word is $FFFF for
 * this area (both planes drawn: $0017D0's DBRA); its upper word is what
 * reached $00910C, or what its frame waits' linked placement ($01101A)
 * left: $0000 after a walk-off or fade, $0108 after a stage clear (the
 * letters $008D9A), or a held object's Y. The sweeps set the upper word
 * to $0000, $0108 and $00AE (a Y seen at tick 21423).
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 38000
 * @sweep FFFC22 0 0 --setreg D2 0000FFFF
 * @sweep FFFC22 0 0 --setreg D2 0108FFFF
 * @sweep FFFC22 0 0 --setreg D2 00AEFFFF
 * @mutant s/handler_tiles(0x1188D0u);/handler_tiles(0x1188D2u);/
 * @mutant s/sor2_sound_request(0x0114u);/sor2_sound_request(0x0115u);/
 * @mutant s/i < 0x200u; i++) sor2_w32(0xFFFF9800u/i < 0x1FFu; i++) sor2_w32(0xFFFF9800u/
 * @mutant s/sor2_w32(0xFFFF9800u + 4u \* i, d2);/sor2_w32(0xFFFF9800u + 4u * i, d2 \& 0xFFFFu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009f2a((uint8_t)in->d[3], in->a[6], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x009F2Au, call, "sor2_area_setup_009f2a", 0u)
