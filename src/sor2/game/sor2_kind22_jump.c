/*
 * Enemy kind $22 (M2.2c): handlers that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $01751C, and a helper of them.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,   /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended */
    OBJ_SPEED_2A = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* bit 7 */
    OBJ_FLAGS_49 = 0x49u,  /* bit 4: held; bit 5: holding; bit 7 */
    OBJ_WAIT = 0x4Au,      /* byte: frames to wait */
    OBJ_OFFSET_Y = 0x5Eu,  /* long: the height above the shadow */
    OBJ_HELD = 0x86u,      /* long: the object it holds */
    OBJ_SPEED_AA = 0xAAu,  /* long: the Y speed of the jump */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 0 */
    SOUND_THROW = 0x020Fu,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/*
 * @routine $018000
 *
 * One frame of kind $22 `self` (A2) in the air: the X speed +$40 = +$2A,
 * the Y speed +$44 = +$AA, the height +$5E grows by the Z speed +$2E,
 * which grows by $4000. Landed (+$5E not negative): +$5E, +$40 and +$44
 * cleared, animation $1A, state $22. Its callers ($017FFA, $018046) read
 * no register it leaves.
 */
void sor2_kind22_air(uint32_t self) {
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    sor2_w32(self + OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_AA));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + 0x4000u);
    const uint32_t y = sor2_r32(self + OBJ_OFFSET_Y) + vz;
    sor2_w32(self + OBJ_OFFSET_Y, y);
    if ((int32_t)y < 0) return;
    sor2_w32(self + OBJ_OFFSET_Y, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    set_anim(self, 0x1Au);
    sor2_w16(self + OBJ_STATE, 0x22u);
}

/* $018186 (the tail $01823E jumps to): +$CE and +$D0 cleared, animation
 * 0, state 2. */
static void stand(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $01823E
 *
 * State $30 of kind $22 (table $01751C), a jump attack, with the
 * dispatcher's D3.B `d3` for the attack test. The hit and hold reactions
 * first ($00541A, $00552C; taken: nothing more); while +$4A is not 0 it
 * counts down and nothing more. At the animation's end (bit 0 of +$1E)
 * it stands (+$CE, +$D0 0, animation 0, state 2). Before, the attack test
 * ($004FB2), then by the animation frame +$18:
 *   6-10: X speed +$40 = +$2A, the height +$5E grows by +$2E, which grows
 *         by $3000; once +$2E is not negative, +$2A = 0 and +$16 = 1;
 *   4-5:  the height grows by +$2E, which grows by $4000; landed (+$5E
 *         not negative) +$5E and +$2E cleared and +$16 = 1;
 *   $0B with +$16 = 1: +$5E = 0, +$2A = $1C000 (negated facing right,
 *         +$0F bit 0 clear) and +$2E = $FFFC0000.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind22_jump_attack(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_WAIT);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT, (uint8_t)(wait - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) != 0u) {
        stand(self);
        return;
    }
    sor2_enemy_hit_test(self, d3);
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame >= 6u && frame <= 10u) {
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_OFFSET_Y, sor2_r32(self + OBJ_OFFSET_Y) + vz);
        const uint32_t nvz = vz + 0x3000u;
        sor2_w32(self + OBJ_SPEED_Z, nvz);
        if ((int32_t)nvz < 0) return;
        sor2_w32(self + OBJ_SPEED_2A, 0u);
        sor2_w16(self + OBJ_ANIM_16, 1u);
        return;
    }
    if (frame == 4u || frame == 5u) {
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, vz + 0x4000u);
        const uint32_t y = sor2_r32(self + OBJ_OFFSET_Y) + vz;
        sor2_w32(self + OBJ_OFFSET_Y, y);
        if ((int32_t)y < 0) return;
        sor2_w32(self + OBJ_OFFSET_Y, 0u);
        sor2_w32(self + OBJ_SPEED_Z, 0u);
        sor2_w16(self + OBJ_ANIM_16, 1u);
        return;
    }
    if (sor2_r16(self + OBJ_ANIM_16) != 1u || frame != 0x0Bu) return;
    sor2_w32(self + OBJ_OFFSET_Y, 0u);
    sor2_w32(self + OBJ_SPEED_2A, 0x0001C000u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFC0000u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) return;
    sor2_w32(self + OBJ_SPEED_2A, 0u - sor2_r32(self + OBJ_SPEED_2A));
}

/* $017E4E (the tail $017BF2 jumps to): bit 7 of +$49 set, bits 4 and 5
 * cleared, +$CE and +$D0 cleared, animation 0, state 2. */
static void let_go(uint32_t self) {
    set8(self + OBJ_FLAGS_49, 0x80u);
    clr8(self + OBJ_FLAGS_49, 0x30u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $017BF2
 *
 * States $1A and $1C of kind $22 (table $01751C), holding a player. +$D0
 * counts down; at 0: animation $30, and with the held object A0 = +$86:
 * bit 5 of self's +$49 (holding) and bit 4 of A0's +$49 (held) are each
 * tested and cleared; both were set: self's bit 0 of +$DE set and bit 7
 * of +$49 cleared, A0's bit 7 of +$48 set and bit 7 of +$49 cleared,
 * state $26 and sound $020F (a throw). Either was clear: it lets go (bit
 * 7 of +$49 set, bits 4 and 5 cleared, +$CE, +$D0 0, animation 0, state
 * 2). The dispatcher reads no register it leaves.
 */
void sor2_kind22_hold_17bf2(uint32_t self) {
    const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, left);
    if (left != 0u) return;
    set_anim(self, 0x30u);
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    const uint8_t f = sor2_r8(self + OBJ_FLAGS_49);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(f & ~0x20u));
    if ((f & 0x20u) == 0u) {
        let_go(self);
        return;
    }
    const uint8_t g = sor2_r8(held + OBJ_FLAGS_49);
    sor2_w8(held + OBJ_FLAGS_49, (uint8_t)(g & ~0x10u));
    if ((g & 0x10u) == 0u) {
        let_go(self);
        return;
    }
    set8(self + OBJ_FLAGS_DE, 0x01u);
    clr8(self + OBJ_FLAGS_49, 0x80u);
    set8(held + OBJ_FLAGS_48, 0x80u);
    clr8(held + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_STATE, 0x26u);
    sor2_sound_request(SOUND_THROW);
}
