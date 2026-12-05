/*
 * Enemy facing (M2.2b).
 */
#include "sor2_game.h"

enum {
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    OBJ_ANIM = 0x0Eu,          /* word; bit 0: faces left */
};

/*
 * @routine $00F06A
 *
 * Every eighth frame ($FFFC11 & 7 is 0), `self` (A2) faces as bit 0 of
 * `dirs` (D1.W, from $00F234: the target not to the left) says: bit 0 of
 * its animation +$0E takes it. Its callers (enemy handlers from $01202E
 * on) load D4, which it changes, before reading it, and read no flag it
 * leaves.
 */
void sor2_face_target_every8(uint32_t self, uint16_t dirs) {
    if ((sor2_r8(FRAME_COUNT) & 7u) != 0u) return;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (dirs & 1u)));
}
