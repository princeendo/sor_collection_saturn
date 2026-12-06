/*
 * SoR2 native game logic: the bare frame wait the enemy states use.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    QUEUE_COUNT = 0xFFFFFC14u, /* word: sprites queued this frame */
    VBLANK_FLAG = 0xFFFFFC10u, /* byte: 2 while waiting; the VBlank handler clears it */
};

/*
 * @routine $001A5E
 *
 * Wait for `frames` + 1 frames (D1.W, the original's DBF count) with no
 * object pass: each sets $FFFC10 = 2, waits for VBlank (sor2_wait_vblank,
 * the original's poll at $001A6C) and clears the sprite count $FFFC14.
 * It leaves D1.W = $FFFF; its callers ($00E6A2, $00E816, $01F384, all
 * with D1 = 0) read no register it leaves.
 */
void sor2_wait_frames_bare(uint16_t frames) {
    do {
        sor2_w8(VBLANK_FLAG, 2u);
        sor2_wait_vblank();
        sor2_w16(QUEUE_COUNT, 0u);
    } while (frames-- != 0u);
}
