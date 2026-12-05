/*
 * $00F6D0 sor2_load_graphics: the stream in A0, the VRAM command in D0.
 * It restores every register; work RAM is compared.
 *
 * Every replay ends at its first frame wait ($001A18's VBlank wait, the
 * platform boundary), so a replay checks the first frame's object pass
 * and that the wait comes first; the unpacking and the DMA request after
 * it are not checked by replay (no capture starts after the wait). The
 * route gives 118 captures, with bit 0 of $FFFC54 set on some and clear
 * on others. The mutants: no first wait (the unpacking runs first), and
 * a bare VBlank wait without $001A18's frame work.
 *
 * @through-waits
 * @unreplayable
 * @every 1
 * @mutant s/    do sor2_wait_frames(0u);/    if (0) sor2_wait_frames(0u); if (0)/
 * @mutant s/    do sor2_wait_frames(0u);/    do sor2_wait_vblank();/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_load_graphics(in->a[0], in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F6D0u, call, "sor2_load_graphics", 2u)
