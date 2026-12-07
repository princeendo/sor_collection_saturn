/*
 * Enemy kind $30 (the state table at $01E674), M2.2c: its state $1A.
 * The enemy pass ($00DD8A) calls it through the table (JSR (A0)) with
 * the object in A2 and reads no register or flag it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_ANIM_ADD = 0xC4u,  /* word: added to the animation */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte: bit 4, no area move this frame */
    FIRST_ENEMY = 0xFFFFF100u,
    SOUND_KIND48 = 0x010Eu,
};

/*
 * @routine $01EC54
 *
 * Kind $30, state $1A: when the animation has ended (+$1E bit 0), the
 * first enemy's (at $FFF100) +$CE goes up by one, state $1C, the
 * animation $32 + the word +$C4 with its facing, and sound $010E. Each
 * frame +$DE bit 4 is set (no area move).
 */
void sor2_kind48_land(uint32_t self) {
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        sor2_w16(FIRST_ENEMY + OBJ_MOVE, (uint16_t)(sor2_r16(FIRST_ENEMY + OBJ_MOVE) + 1u));
        sor2_w16(self + OBJ_STATE, 0x1Cu);
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x32u));
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + sor2_r16(self + OBJ_ANIM_ADD)));
        sor2_sound_request(SOUND_KIND48);
    }
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
}
