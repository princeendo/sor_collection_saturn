/*
 * Kind $32 enemies (state table $01F626, Stage 8): the leap and the hold
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left (the low byte is +$0F) */
    OBJ_ANIM_LO = 0x0Fu,  /* byte */
    OBJ_16 = 0x16u,       /* word: 1 on the ground */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_ANIM_DONE = 0x1Eu, /* byte; bit 0: the animation has ended */
    OBJ_LEAP_X = 0x2Au,   /* long: the leap's speed */
    OBJ_RISE = 0x2Eu,     /* long: the leap's height speed */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_SPEED_Y = 0x44u,  /* long */
    OBJ_FLAGS_48 = 0x48u, /* byte */
    OBJ_FLAGS_49 = 0x49u, /* byte; bit 4: held, bit 5: holding, bit 7 */
    OBJ_TIMER = 0x50u,    /* word */
    OBJ_HEIGHT = 0x5Eu,   /* long: the height (negative: in the air) */
    OBJ_HELD = 0x86u,     /* long: the object held */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word: the hold's count */
    OBJ_FLAGS_DE = 0xDEu, /* byte */
    GRAVITY = 0x4000u,
    SOUND_JUMP = 0x0421u,
    SOUND_LAND = 0x0422u,
    SOUND_THROW = 0x021Du,
};

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* Animation 0 (facing kept), state 2, +$CE and +$D0 cleared ($01FF20,
 * $01FDE0 and $01FEDE share it). */
static void stand(uint32_t self) {
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $01FE38
 *
 * Kind $32's leap. On frames 3 and 4 it is in the air: +$44 = +$2A, the
 * height +$5E += the rise +$2E, then +$2E += $4000; when the height is
 * no longer negative it lands (+$5E, +$40, +$2A, +$2E cleared, +$16 = 1,
 * sound $0422). On frame 5 while on the ground (+$16 = 1) it takes off:
 * sound $0421, +$5E cleared, +$2A = $FFFF0000 (negated when facing right,
 * bit 0 of +$0F clear) and +$2E = $FFF90000; then, when the animation
 * has ended, it stands (state 2). Otherwise, and after the air frames,
 * when the animation has ended it stands, bit 0 of +$DE cleared, bit 7
 * of +$49 set and +$50 = $0A. The pass reads no register it leaves.
 */
void sor2_kind32_leap(uint32_t self) {
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 4u || frame == 3u) {
        sor2_w32(self + OBJ_SPEED_Y, sor2_r32(self + OBJ_LEAP_X));
        const uint32_t rise = sor2_r32(self + OBJ_RISE);
        sor2_w32(self + OBJ_RISE, rise + GRAVITY);
        const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + rise;
        sor2_w32(self + OBJ_HEIGHT, height);
        if ((height & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_LEAP_X, 0u);
            sor2_w32(self + OBJ_RISE, 0u);
            sor2_w16(self + OBJ_16, 1u);
            sor2_sound_request(SOUND_LAND);
        }
    } else if (sor2_r16(self + OBJ_16) == 1u && frame == 5u) {
        sor2_sound_request(SOUND_JUMP);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w32(self + OBJ_LEAP_X, 0xFFFF0000u);
        sor2_w32(self + OBJ_RISE, 0xFFF90000u);
        if ((sor2_r8(self + OBJ_ANIM_LO) & 1u) == 0u) sor2_w32(self + OBJ_LEAP_X, 0x00010000u);
        if ((sor2_r8(self + OBJ_ANIM_DONE) & 1u) != 0u) stand(self);
        return;
    }
    if ((sor2_r8(self + OBJ_ANIM_DONE) & 1u) == 0u) return;
    stand(self);
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    set8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_TIMER, 0x0Au);
}

/*
 * @routine $01FCFC
 *
 * Kind $32 holding: a hit ($00541A) takes over. While it holds (bit 5 of
 * +$49) an object +$86 that is held (bit 4 of its +$49), +$D0 counts
 * down; at 0 it throws: +$2E = $FFFD0000, bit 7 of the held object's
 * +$48 set and of its +$49 cleared, bits 5 and 7 of its own +$49
 * cleared, bit 0 of +$DE set, sound $021D, animation $40 (facing kept),
 * state $22. When the hold is broken: bit 7 of +$49 set, bits 4 and 5
 * cleared, and it stands (state 2). The pass reads no register it
 * leaves.
 */
void sor2_kind32_holding(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) == 0u || (sor2_r8(held + OBJ_FLAGS_49) & 0x10u) == 0u) {
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x30u));
        stand(self);
        return;
    }
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_D0) - 1u);
    sor2_w16(self + OBJ_D0, count);
    if (count != 0u) return;
    sor2_w32(self + OBJ_RISE, 0xFFFD0000u);
    set8(held + OBJ_FLAGS_48, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x20u);
    clear8(held + OBJ_FLAGS_49, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x80u);
    set8(self + OBJ_FLAGS_DE, 0x01u);
    sor2_sound_request(SOUND_THROW);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x40u));
    sor2_w16(self + OBJ_STATE, 0x22u);
}
