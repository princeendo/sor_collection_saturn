/*
 * $009CBE sor2_area_setup_009cbe ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $0116, $FFE7B0-$FFEBAF cleared, 20 longs
 * cleared through $00910C's A1, $FFFC72/$FFFC66/$FFFC74 cleared, the
 * locks $FF, the tiles $100000, then the tail $00A482. Inputs: the
 * caller's D3.B, $00910C's A6 (the area's palette) and A1 (past the
 * area's $FF0000 stream; the replay's captured A1). $00910C's callers
 * read no register it leaves. Work RAM, the sound requests and VDP
 * writes are compared, through the frame waits and the queued DMA.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 33490
 * @sweep FFFC22 0 0 --set8 FFFC67 5A --set8 FFFC76 A5 --set8 FFFC77 5A
 * @mutant s/sor2_w32(a1 + 4u \* i, 0u);/sor2_w32(a1 + 4u * i + 4u, 0u);/
 * @mutant s/i < 20u; i++) sor2_w32(a1/i < 19u; i++) sor2_w32(a1/
 * @mutant s/sor2_sound_request(0x0116u);/sor2_sound_request(0x0117u);/
 * @mutant s/    sor2_w16(0xFFFFFC66u, 0u);/    (void)0;/
 * @mutant s/    sor2_w32(LIMIT_NEXT, 0u);/    sor2_w16(LIMIT_NEXT, 0u);/
 * @mutant s/    locks(0xFFu, 0xFFu);/    locks(0xFFu, 0u);/
 * @mutant s/    handler_tiles(0x100000u);/    handler_tiles(0x100002u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009cbe((uint8_t)in->d[3], in->a[6], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x009CBEu, call, "sor2_area_setup_009cbe", 0u)
