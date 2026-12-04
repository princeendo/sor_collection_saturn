/*
 * The end of a game frame (M2.2b): the object pass, the sprite-queue reset
 * and the wait for VBlank, the platform boundary sor2_wait_vblank.
 */
#include "sor2_game.h"

enum {
    SPRITE_QUEUE = 0xFFFFEC80u, /* the sprite link list the VBlank side reads */
    QUEUE_COUNT = 0xFFFFFC14u,  /* word: sprites queued this frame */
    VBLANK_FLAG = 0xFFFFFC10u,  /* byte: 3 while waiting; the VBlank handler clears it */
    VBLANK_FC4B = 0xFFFFFC4Bu,  /* byte: cleared (SF) before the wait */
};

/*
 * @routine $001A18
 *
 * Wait for `frames` + 1 frames (D1.W, the original's DBF count; $FFFF is
 * 65,536 frames). Each one runs the object pass ($020BDC), ends the
 * sprite queue (with no sprite queued, the first entry's four words
 * cleared; else the link byte of the last one, $FFEC80 + 8 * count - 5,
 * cleared), sets $FFFC10 = 3 and $FFFC4B = 0, waits for VBlank
 * (sor2_wait_vblank) and clears the count $FFFC14. It saves D1 around the
 * pass and leaves D1.W = $FFFF; its callers (116 of them, the scripts'
 * frame waits) read no other register it leaves.
 */
void sor2_wait_frames(uint16_t frames) {
    do {
        sor2_object_pass();
        const uint16_t count = sor2_r16(QUEUE_COUNT);
        if (count == 0u) {
            sor2_w16(SPRITE_QUEUE + 0u, 0u);
            sor2_w16(SPRITE_QUEUE + 2u, 0u);
            sor2_w16(SPRITE_QUEUE + 4u, 0u);
            sor2_w16(SPRITE_QUEUE + 6u, 0u);
        } else {
            sor2_w8(SPRITE_QUEUE + (uint32_t)(int32_t)(int16_t)(uint16_t)(count << 3) - 5u, 0u);
        }
        sor2_w8(VBLANK_FLAG, 3u);
        sor2_w8(VBLANK_FC4B, 0u);
        sor2_wait_vblank();
        sor2_w16(QUEUE_COUNT, 0u);
    } while (frames-- != 0u);
}
