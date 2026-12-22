/* Sound requests and the frame waits. */
#include "sor1_game.h"

/* @routine $01069E
 * A request already waiting is not queued twice; a full queue drops it.
 * @routine $0035D6
 * A jump here.
 * @routine $005976
 * Another. */
void sor1_sound_queue(uint8_t request) {
    enum { QUEUE = 0xFFF00A, SLOTS = 3 };
    for (uint32_t i = 0; i < SLOTS; i++) {
        if (sor1_r8(QUEUE + i) == request) return;
    }
    for (uint32_t i = 0; i < SLOTS; i++) {
        if (sor1_r8(QUEUE + i) == 0u) {
            sor1_w8(QUEUE + i, request);
            return;
        }
    }
}

/* @routine $010502 */
void sor1_frame_wait(void) {
    sor1_w8(0xFFFA00u, 1u);
    sor1_wait_vblank();
}

/* @routine $010514 */
void sor1_frame_wait_short(void) {
    sor1_w8(0xFFFA00u, 2u);
    sor1_wait_vblank();
}
