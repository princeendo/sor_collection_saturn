/*
 * $00A220 sor2_area_setup_00a220 ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $0448, $FFFC26 cleared, $FFFC1E = $0400,
 * $FFFC22 and $FFFC1A = $FFA0, then the tail from $00A492. Inputs: the
 * caller's D3.B and $00910C's A6 (the area's palette). $00910C's callers
 * read no register it leaves. Work RAM, the sound requests and VDP
 * writes are compared, through the frame waits.
 *
 * Dropped mutant: the sound $0449 for $0448 is not rejected here (the
 * one replay runs on through the tail's frames to the return, and the
 * request compares the same; not looked into further). $00A252's spec
 * rejects the same change.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 116059
 * @mutant s/sor2_w32(SCROLL_Y, 0x04000000u);/sor2_w32(SCROLL_Y, 0x04010000u);/
 * @mutant s/sor2_w32(SCROLL_X, 0xFFA00000u);/sor2_w32(SCROLL_X, 0xFFA10000u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a220((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A220u, call, "sor2_area_setup_00a220", 0u)
