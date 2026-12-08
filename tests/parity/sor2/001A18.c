/*
 * $001A18 sor2_wait_frames: the count in D1.W. A replay ends at the first
 * wait for VBlank ($001A4E; sor2_wait_vblank), so work RAM is compared
 * after the first frame's object pass and sprite queue end; the later
 * frames are the same code. Callers read no register before the wait.
 *
 * @every 64
 * The object pass sets the count $FFFC14 when it runs ($FFFC17 nonzero),
 * so the sweeps turn it off to reach an empty queue and other counts.
 * @sweep FFFC14 0 0 --set8 FFFC17 00 --set8 FFFC14 00 --set8 FFFC15 00 --set8 FFEC80 55 --set8 FFEC83 55 --set8 FFEC85 55 --set8 FFEC87 55
 * @sweep FFFC14 1 9 --set8 FFFC17 00 --set8 FFFC14 00 --set8 FFFC15 00
 * @mutant s/if (count == 0u) {/if (count == 1u) {/
 * @mutant s/(count << 3) - 5u, 0u);/(count << 3) - 4u, 0u);/
 * @mutant s/sor2_w8(VBLANK_FLAG, 3u);/sor2_w8(VBLANK_FLAG, 2u);/
 * @mutant s/sor2_w8(VBLANK_FC4B, 0u);//
 * @mutant s/sor2_w16(SPRITE_QUEUE + 6u, 0u);//
 * @mutant s/        in.d2 = sor2_object_pass(in.d2);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_wait_frames((uint16_t)in->d[1]);
    return true; /* not reached: the wait ends the run */
}

SOR2_PARITY_ENTRY(0x001A18u, call, "sor2_wait_frames", 0u)
