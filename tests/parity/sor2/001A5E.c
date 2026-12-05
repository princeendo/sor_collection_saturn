/*
 * $001A5E sor2_wait_frames_bare: the count in D1.W. A replay ends at the
 * first wait for VBlank ($001A6C; sor2_wait_vblank), so work RAM is
 * compared after $FFFC10 = 2; the later frames are the same code. Callers
 * read no register before the wait.
 *
 * @every 1
 * @join-every 1
 * @sweep FFFC10 0 0 --set8 FFFC10 03
 * @mutant s/sor2_w8(VBLANK_FLAG, 2u);/sor2_w8(VBLANK_FLAG, 3u);/
 * @mutant s/        sor2_w8(VBLANK_FLAG, 2u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_wait_frames_bare((uint16_t)in->d[1]);
    return true; /* not reached: the wait ends the run */
}

SOR2_PARITY_ENTRY(0x001A5Eu, call, "sor2_wait_frames_bare", 0u)
