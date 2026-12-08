/*
 * $00910C sor2_area_setup: the caller's D3.B and D2 (the D2 contract:
 * D2's upper word is $0000, $0108 after a stage clear or duel round, or
 * a held object's link +$06; the routine writes D2.W itself). Its
 * callers read no register it leaves. Every call is captured (63; 7 in
 * Stage 1). Replays run through the frame waits, the DMA and the tile
 * loads into the area's set-up handler, so every one of the 63 reaches
 * a lifted handler and the RAM it fills ($FF9800's D2 fills included)
 * is compared. No capture holds an object across the DMA wait, so that
 * wait's own D2 result is checked only by $020BDC's and $01101A's specs.
 *
 * @through-waits
 * @through-dma
 * @through-tiles
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFCC9 FF
 * @mutant s/sor2_w8(0xFFFFFCC9u, 0u);/sor2_w8(0xFFFFFCC9u, 1u);/
 * @mutant s/    sor2_w8(0xFFFFFCC9u, 0u);//
 * @mutant s/    if (r\[0\] != 0u || r\[1\] != 0u) d2 |= 0xFFFFu;//
 * @mutant s/d2 = (d2 \& 0xFFFF0000u) | (uint32_t)(r\[2\] \& 0x7Fu);/d2 = (uint32_t)(r[2] \& 0x7Fu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup((uint8_t)in->d[3], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00910Cu, call, "sor2_area_setup", 2u)
