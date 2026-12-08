/*
 * $00F6D0 sor2_load_graphics: the stream in A0, the VRAM command in D0.
 * It restores every register; work RAM is compared.
 *
 * Replays run through the frame waits ($001A18's VBlank wait, the
 * platform boundary) to the return: the first frame's object pass, the
 * wait for bit 0 of $FFFC54, the unpacking to $FFA900, the command and
 * the DMA length at $FFFC56-$FFFC5D, the last wait and bit 0 set again;
 * the number of waits is compared too. @through-dma clears bit 0 of
 * $FFFC54 at each wait, as VBlank does after the queued DMA: without it
 * the route's captures with that bit set never leave the wait (58 of
 * 118 stopped at the instruction limit). So the loop always ends after
 * one wait here; a lift that did not test the bit is not rejected.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @mutant s/    do sor2_wait_frames(0u);/    if (0) sor2_wait_frames(0u); if (0)/
 * @mutant s/    do sor2_wait_frames(0u);/    do sor2_wait_vblank();/
 * @mutant s/^    sor2_wait_frames(0u);$//
 * @mutant s/sor2_w32(DMA_COMMAND, cmd);/sor2_w32(DMA_COMMAND, cmd + 1u);/
 * @mutant s/DMA_BUFFER) >> 1)/DMA_BUFFER) >> 2)/
 * @mutant s/(0x9400u + (words >> 8))/(0x9300u + (words >> 8))/
 * @mutant s/(words \& 0xFFu)/((words + 1u) \& 0xFFu)/
 * @mutant s/| 0x01u));/| 0x02u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_load_graphics(in->a[0], in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F6D0u, call, "sor2_load_graphics", 2u)
