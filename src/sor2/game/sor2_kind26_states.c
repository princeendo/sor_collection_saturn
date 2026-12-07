/*
 * Enemy kind $26 (M2.2c): two of its state handlers, which the enemy
 * dispatcher ($00DD9E) reaches through the kind's state table at $012948
 * (a long a state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,  /* word: frames left on the animation frame */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation has ended */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long: the height's speed */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_FLAGS_49 = 0x49u, /* bit 4 held, 5 holding, 7 a candidate */
    OBJ_HEIGHT = 0x5Eu,   /* long; its high word the height (negative: above) */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word */
    OBJ_FLAGS_DE = 0xDEu, /* bit 0 */
    SHAKE = 0xFFFFFC4Cu,  /* byte: frames the screen shakes */
    GRAVITY = 0x4000u,
    WAKE_RANGE_X = 0x90u, /* |dX| up to this wakes it */
    LAND_SOUND = 0x0426u,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static void set_anim(uint32_t obj, uint16_t anim) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $0138C0
 *
 * State $2A of kind $26 (table $012948): `self` (A2) waits until the
 * target ($00F234) is at |dX| up to $90, then animation 0 (keeping the
 * facing bit), state 2, +$CE and +$D0 0, +$DE bit 0 cleared, +$49 bit 7
 * set. The dispatcher reads no register it leaves.
 */
void sor2_kind26_wait_state(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found || t.dx > WAKE_RANGE_X) return;
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    or8(self + OBJ_FLAGS_49, 0x80u);
}

/*
 * @routine $0139D2
 *
 * State $34 of kind $26 (table $012948), a leap. The hit and hold
 * reactions first ($00541A, $00552C; taken: nothing more). At the
 * animation's end (bit 0 of +$1E) it stands (code shared at $01398E:
 * +$CE and +$D0 0, animation 0, state 2). Before, on frame +$18 = 2: +$40
 * = +$2A, the height +$5E falls by its speed +$2E, which grows by $4000;
 * when the height is no longer negative it lands: +$5E, +$40, +$2A and
 * +$2E 0, +$16 = 1, the screen shakes ($FFFC4C = $1F) and sound $0426.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind26_leap_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_D0, 0u);
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, speed + GRAVITY);
    const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + speed;
    sor2_w32(self + OBJ_HEIGHT, height);
    if ((height & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    sor2_w16(self + OBJ_ANIM_16, 1u);
    sor2_w8(SHAKE, 0x1Fu);
    sor2_sound_request(LAND_SOUND);
}
