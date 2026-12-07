/*
 * A player's air attack state (M2.2c; the route 2p-ms-air).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* byte; bit 0 */
    OBJ_FRAME = 0x18u,    /* word */
    OBJ_VISIBLE = 0x1Eu,  /* byte; bit 0: the animation ended */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_MOVE_X = 0x40u,   /* word: the X step */
    OBJ_FLAGS_48 = 0x48u, /* byte; bit 2: landed */
    OBJ_HIT_STOP = 0x4Au, /* byte */
    OBJ_Z = 0x5Eu,        /* long: the height, negative in the air */
    OBJ_9E = 0x9Eu,       /* byte */
    GRAVITY = 0x00004000u,
};

/*
 * @routine $00B30C
 *
 * A player state (the dispatch at $00B47A, $00B516): the hit and hold
 * reactions first ($00541A, $00552C; taken: nothing more). While the
 * hit-stop byte +$4A is not 0 it counts down. When the animation has
 * ended (+$1E bit 0), `self` (A2) stands: +$48 bit 2 cleared, the word
 * +$5E cleared, animation 0, state 2, +$9E = 0. Else, unless it has
 * landed (+$48 bit 2) or is at frame $0C, it attacks ($004CBE, with the
 * dispatcher's D3.B `d3`) and falls: the height +$5E gains the Z speed
 * +$2E, which gains $4000. While that speed is negative or the height
 * is, the X step +$40 (a word) moves 4 toward the facing (+4 facing
 * left); otherwise it lands: +$48 bit 2 set, sound $0422 and height 0.
 * The dispatcher reads no register it leaves.
 */
void sor2_player_air_attack(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t stop = sor2_r8(self + OBJ_HIT_STOP);
    if (stop != 0u) {
        sor2_w8(self + OBJ_HIT_STOP, (uint8_t)(stop - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) != 0u) {
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & ~0x04u));
        sor2_w16(self + OBJ_Z, 0u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
        sor2_w16(self + OBJ_STATE, 0x0002u);
        sor2_w8(self + OBJ_9E, 0u);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) != 0u) return;
    if (sor2_r16(self + OBJ_FRAME) == 0x000Cu) return;
    sor2_hit_test(self, d3);
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_Z, sor2_r32(self + OBJ_Z) + vz);
    const uint32_t nvz = vz + GRAVITY;
    sor2_w32(self + OBJ_SPEED_Z, nvz);
    if ((nvz & 0x80000000u) != 0u || (sor2_r32(self + OBJ_Z) & 0x80000000u) != 0u) {
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
            sor2_w16(self + OBJ_MOVE_X, (uint16_t)(sor2_r16(self + OBJ_MOVE_X) + 4u));
        } else {
            sor2_w16(self + OBJ_MOVE_X, (uint16_t)(sor2_r16(self + OBJ_MOVE_X) - 4u));
        }
        return;
    }
    sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) | 0x04u));
    sor2_sound_request(0x0422u);
    sor2_w32(self + OBJ_Z, 0u);
}
