/*
 * SoR2 native game logic: is an object outside the screen's width (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_X = 0x20u,             /* word: X in the stage */
    CAMERA_X = 0xFFFFFC22u,    /* word: added to an object's X for its screen X */
};

static const int16_t SCREEN_RIGHT = 0x0140; /* the screen's width, 320 */

/*
 * @routine $01A94C
 *
 * True (the original's C set) when `self`'s (A2) X +$20 plus $FFFC22, as
 * a signed word, is left of 0 or right of 320. D0 is restored; its callers
 * ($0140AC in enemy kind 8's handler $01409A, $0149EC in kind 12's
 * $014664, and ten more in the other enemy kinds' handlers) read C alone.
 */
bool sor2_off_screen_x(uint32_t self) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    return x < 0 || x > SCREEN_RIGHT;
}
