/*
 * SoR2 native game logic: enemy kind $3A (table $0207F2) waiting for the
 * camera, with its sound every few seconds (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_SLOT_CMD = 0x1Eu,   /* byte, in each linked slot */
    OBJ_LINK = 0x1Fu,       /* byte: the next linked slot when above 0 */
    OBJ_FLAGS_49 = 0x49u,   /* byte */
    OBJ_SOUND_WAIT = 0xC0u, /* word: frames to the next sound */
    SLOTS = 0xFFFFFA00u,    /* $20 bytes a slot */
    CAMERA_X = 0xFFFFFC22u, /* word: minus the camera's X */
    START_CAMERA_X = 0x04C0u,
    SOUND = 0x0451u,
    SOUND_WAIT_RANGE = 0xC8u,
    SOUND_WAIT_BASE = 0xA0u,
    STATE_START = 0x02u,
    ANIM_START = 0x30u,
    SLOT_CMD_START = 0x1Cu,
};

/*
 * @routine $020934
 *
 * State $18 of kind $3A (table $0207F2): +$C0 counts down; when it goes
 * negative it is reloaded with $A0 + a random number below $C8 ($00F6A0)
 * and sound $0451 is requested. When the camera's X (-$FFFC22) is
 * exactly $04C0 it starts: state 2, animation $30 (keeping the facing
 * bit), bit 7 of +$49 set, and +$1E = $1C in each slot of its chain
 * ($FFFA00 + 32 * +$1F, while +$1F is above 0, signed). The dispatcher
 * reads no register it leaves.
 */
void sor2_kind58_wait(uint32_t self) {
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_SOUND_WAIT) - 1u);
    sor2_w16(self + OBJ_SOUND_WAIT, wait);
    if ((wait & 0x8000u) != 0u) {
        sor2_w16(self + OBJ_SOUND_WAIT, (uint16_t)(sor2_random_below(SOUND_WAIT_RANGE) + SOUND_WAIT_BASE));
        sor2_sound_request(SOUND);
    }
    if ((uint16_t)(0u - sor2_r16(CAMERA_X)) != START_CAMERA_X) return;
    sor2_w16(self + OBJ_STATE, STATE_START);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_START));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    uint32_t obj = self;
    for (;;) {
        const int8_t link = (int8_t)sor2_r8(obj + OBJ_LINK);
        if (link <= 0) return;
        obj = SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)link << 5);
        sor2_w8(obj + OBJ_SLOT_CMD, SLOT_CMD_START);
    }
}
