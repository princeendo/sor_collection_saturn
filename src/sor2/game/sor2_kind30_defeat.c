/*
 * Enemy kind $30 (M2.2c): its state 8 handler, which the enemy dispatcher
 * ($00DD9E) reaches through the kind's state table at $01E674 (a long a
 * state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM_16 = 0x16u,  /* word: frames left on the animation frame */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation has ended */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_HEALTH = 0x80u,   /* word */
    OBJ_PART = 0xAAu,     /* long: its other object */
    SHAKE = 0xFFFFFC4Cu,  /* byte: frames the screen shakes */
    MUSIC_REQUEST = 0x0001u,
    FALL_SOUND = 0x0426u,
};

/*
 * @routine $01F49C
 *
 * State 8 of kind $30 (table $01E674): `self` (A2) defeated. Each frame
 * sound request 1 and health +$80 = 0. Until the animation ends (bit 0
 * of +$1E): on frame +$18 = 3 with +$16 = 1, the screen shakes ($FFFC4C
 * = $0F) and sound $0426. At the end its other object +$AA frees its slot
 * chain ($00570A) and leaves play (+$00 = 0, +$49 = 0, +$1E = 0), and so
 * does self (+$00 = 0, +$1E = 0). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind30_defeated(uint32_t self) {
    sor2_sound_request(MUSIC_REQUEST);
    sor2_w16(self + OBJ_HEALTH, 0u);
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        if (sor2_r16(self + OBJ_FRAME) == 3u && sor2_r16(self + OBJ_ANIM_16) == 1u) {
            sor2_w8(SHAKE, 0x0Fu);
            sor2_sound_request(FALL_SOUND);
        }
        return;
    }
    const uint32_t part = sor2_r32(self + OBJ_PART);
    sor2_free_slot_chain(part);
    sor2_w16(part + OBJ_STATE, 0u);
    sor2_w8(part + OBJ_FLAGS_49, 0u);
    sor2_w8(part + OBJ_FLAGS_1E, 0u);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_1E, 0u);
}
