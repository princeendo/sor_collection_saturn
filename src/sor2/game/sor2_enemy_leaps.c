/*
 * Enemy leaps and falls after Stage 1 (M2.2c): state handlers of kinds
 * $0E (table $014DB2), $14 ($01C110), $1A ($0184D2), $20 ($0199C0), $22
 * ($01751C) and $32 ($01F626) that the enemy dispatcher ($00DDE6) reaches.
 * Each moves the height by the Z speed under gravity and lands. The
 * dispatcher reads no register a handler leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_POS_Y = 0x06u,     /* long */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,
    OBJ_ANIM_STEP = 0x16u, /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* bit 0: holds the object at +$34 */
    OBJ_LINKED = 0x34u,    /* long */
    OBJ_MOVE_X = 0x40u,    /* long: this frame's X move */
    OBJ_MOVE_Y = 0x44u,    /* long */
    OBJ_FLAGS_48 = 0x48u,
    OBJ_FLAGS_49 = 0x49u,
    OBJ_FREEZE = 0x4Au,    /* byte: hit-stop frames */
    OBJ_TIMER_50 = 0x50u,  /* word */
    OBJ_OFFSET_X = 0x5Au,  /* word */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height (negative: in the air) */
    OBJ_CARRIED = 0x86u,   /* long: the object it carries */
    OBJ_DAMAGE = 0x8Eu,    /* word */
    OBJ_92 = 0x92u,        /* word */
    OBJ_SPEED_Y = 0xAAu,   /* long */
    OBJ_MOVE = 0xCEu,      /* word: the next move */
    OBJ_COUNT = 0xD0u,     /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 0; bit 4: no area move after the handler */
    GRAVITY = 0x4000u,
    SOUND_LAND = 0x0422u,
};

static inline __attribute__((unused)) void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static inline __attribute__((unused)) void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static inline __attribute__((unused)) bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }
static inline __attribute__((unused)) void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/* Stand again: animation 0, state 2, +$CE and +$D0 cleared (the tails at
 * $015712, $018B28, $01BBB4, $01D25A and $01FF20). */
static inline __attribute__((unused)) void stand(uint32_t self) {
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
}

/* One frame of a leap: +$40 takes the X speed; the height +$5E moves by
 * the Z speed +$2E, which gains $4000. When the height is not negative
 * (the ADD.L's N), +$5E, +$40, +$2A and +$2E are cleared and +$16 = 1:
 * true (landed). */
static inline __attribute__((unused)) bool leap_step(uint32_t self) {
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) != 0u) return false;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_MOVE_X, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    sor2_w16(self + OBJ_ANIM_STEP, 1u);
    return true;
}

/* Count the hit-stop +$4A down: true while it ran (the state returns). */
static inline __attribute__((unused)) bool frozen(uint32_t self) {
    const uint8_t n = sor2_r8(self + OBJ_FREEZE);
    if (n == 0u) return false;
    sor2_w8(self + OBJ_FREEZE, (uint8_t)(n - 1u));
    return true;
}

/*
 * @routine $01D206
 *
 * A leap of kind $14 (table $01C110): the hit and held reactions first
 * ($00541A, $00552C; either taken ends the frame). On animation frame 3
 * it moves through the air (leap_step). Then, once the animation's last
 * frame was shown (+$1E bit 0), it stands (state 2).
 */
void sor2_kind20_leap_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_r16(self + OBJ_FRAME) == 3u) (void)leap_step(self);
    if (last_frame(self)) stand(self);
}

/*
 * @routine $018B44
 *
 * A jump attack of kind $1A (table $0184D2): the hit and held reactions
 * first ($00541A, $00552C; either taken ends the frame), then the
 * hit-stop +$4A counted down. Once the animation's last frame was shown
 * (+$1E bit 0) it stands (height 0, state 2, the tail at $018B24).
 * Otherwise the attack's hit test ($004FB2, with the dispatcher's D3.B
 * `d3`), and on animation frame 2 it moves through the air (leap_step).
 * Still in the air and not in state $20, with a target ($00F234) no more
 * than 7 away in depth and $46 across, it starts state $20 (animation
 * $38, sound $021F). Then the last-frame test again.
 */
void sor2_kind26_jump_attack_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (frozen(self)) return;
    if (!last_frame(self)) {
        sor2_enemy_hit_test(self, d3);
        if (sor2_r16(self + OBJ_FRAME) == 2u && !leap_step(self) && sor2_r16(self + OBJ_STATE) != 0x20u) {
            const sor2_target_t t = sor2_pick_target(self);
            if (t.found && t.dy <= 7u && t.dx <= 0x46u) {
                set_anim(self, 0x38u);
                sor2_w16(self + OBJ_STATE, 0x20u);
                sor2_sound_request(0x021Fu);
                return;
            }
        }
        if (!last_frame(self)) return;
    }
    sor2_w32(self + OBJ_HEIGHT, 0u);
    stand(self);
}

/*
 * @inside $01D1D0
 *
 * Kind $14 lets go: when it holds an object (+$32 bit 0, cleared), that
 * object (+$34) gets state 0 and its +$49 and +$1E cleared; then the same
 * for `self` (A2). Its callers read no register it leaves (A0).
 */
static void kind20_let_go(uint32_t self) {
    const uint8_t f = sor2_r8(self + OBJ_FLAGS_32);
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(f & ~0x01u));
    if ((f & 0x01u) != 0u) {
        const uint32_t held = sor2_r32(self + OBJ_LINKED);
        sor2_w16(held + OBJ_STATE, 0u);
        sor2_w8(held + OBJ_FLAGS_49, 0u);
        sor2_w8(held + OBJ_FLAGS_1E, 0u);
    }
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_FLAGS_1E, 0u);
}

/*
 * @routine $01D2EE
 *
 * A fall of kind $14 (table $01C110): the Y position +$06 moves by the
 * speed +$2E, which gains $4000. +$D0 counts down; at zero it lets go
 * ($01D1D0); otherwise +$DE bit 4 is set (no area move this frame).
 */
void sor2_kind20_fall_state(uint32_t self) {
    const uint32_t v = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_POS_Y, sor2_r32(self + OBJ_POS_Y) + v);
    sor2_w32(self + OBJ_SPEED_Z, v + GRAVITY);
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, n);
    if (n == 0u) {
        kind20_let_go(self);
        return;
    }
    or8(self + OBJ_FLAGS_DE, 0x10u);
}

/*
 * @routine $0158AA
 *
 * Barbon's leap (kind $0E, table $014DB2): the hit and held reactions
 * first ($00541A, $00552C; either taken ends the frame). Once the
 * animation's last frame was shown (+$1E bit 0) it stands (state 2, the
 * tail at $015712); else on animation frame 2 it moves through the air
 * (leap_step).
 */
void sor2_barbon_leap(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (last_frame(self)) {
        stand(self);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) == 2u) (void)leap_step(self);
}

/*
 * @routine $01847A
 *
 * A drop of kind $22 (table $01751C): +$40 and +$44 take the X and Y
 * speeds (+$2A, +$AA); the height +$5E moves by the Z speed +$2E, which
 * gains $4000. Once the height is not negative: +$5E, +$40 and +$44
 * cleared, animation $1A, state $40, +$DE bit 0 cleared and +$49 bit 7
 * set.
 */
void sor2_kind34_drop_state(uint32_t self) {
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_MOVE_Y, sor2_r32(self + OBJ_SPEED_Y));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_MOVE_X, 0u);
    sor2_w32(self + OBJ_MOVE_Y, 0u);
    set_anim(self, 0x1Au);
    sor2_w16(self + OBJ_STATE, 0x40u);
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    or8(self + OBJ_FLAGS_49, 0x80u);
}

/*
 * @routine $02063A
 *
 * A jump attack of kind $32 (table $01F626), as $018B44 with other
 * values: the hit and held reactions, the hit-stop +$4A; at the last
 * frame it stands (state 2, the tail at $01FF20; the height is left).
 * Otherwise the hit test ($004FB2, `d3`), and on frame 2 the leap; a
 * landing requests sound $0422. Still in the air and not in state $36,
 * with a target ($00F234) no more than 9 away in depth and $64 across, it
 * starts state $36: animation $38 and sound $021D beyond $5A across,
 * else animation $36. Then the last-frame test again.
 */
void sor2_kind50_jump_attack_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (frozen(self)) return;
    if (!last_frame(self)) {
        sor2_enemy_hit_test(self, d3);
        if (sor2_r16(self + OBJ_FRAME) == 2u) {
            if (leap_step(self)) {
                sor2_sound_request(SOUND_LAND);
            } else if (sor2_r16(self + OBJ_STATE) != 0x36u) {
                const sor2_target_t t = sor2_pick_target(self);
                if (t.found && t.dy <= 9u && t.dx <= 0x64u) {
                    sor2_w16(self + OBJ_STATE, 0x36u);
                    if (t.dx > 0x5Au) {
                        set_anim(self, 0x38u);
                        sor2_sound_request(0x021Du);
                    } else {
                        set_anim(self, 0x36u);
                    }
                    return;
                }
            }
        }
        if (!last_frame(self)) return;
    }
    stand(self);
}

/*
 * @routine $01A65E
 *
 * Kind $20 (table $0199C0) carrying an object up and throwing it: the
 * height +$5E moves by the Z speed +$2E, the carried object (+$86) takes
 * the same height, and the speed gains $8000. Once the height's word is
 * not below -$78 (signed), the carried object is thrown: animation $16,
 * state $0A, +$49 bit 7 cleared, +$48 bit 7 set and bits 1, 2, 3 and 6
 * cleared, +$40's word from +$5A (cleared), the Z speed from `self` plus
 * 2 in its high word, +$92 = 3 and damage +$8E = $20. `self` then gets
 * +$49 bit 7 set and bits 4, 5 cleared, +$DE bit 0 cleared, X speed
 * $40000 (negated facing right), animation $30, state $2E and +$50 = $14.
 */
void sor2_kind32_carry_state(uint32_t self) {
    const uint32_t other = sor2_r32(self + OBJ_CARRIED);
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
    sor2_w32(other + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT));
    sor2_w32(self + OBJ_SPEED_Z, vz + 0x8000u);
    if ((int16_t)sor2_r16(self + OBJ_HEIGHT) < -0x78) return;
    set_anim(other, 0x16u);
    sor2_w16(other + OBJ_STATE, 0x0Au);
    clear8(other + OBJ_FLAGS_49, 0x80u);
    or8(other + OBJ_FLAGS_48, 0x80u);
    clear8(other + OBJ_FLAGS_48, 0x04u);
    clear8(other + OBJ_FLAGS_48, 0x08u);
    clear8(other + OBJ_FLAGS_48, 0x02u);
    clear8(other + OBJ_FLAGS_48, 0x40u);
    sor2_w16(other + OBJ_MOVE_X, sor2_r16(other + OBJ_OFFSET_X));
    sor2_w16(other + OBJ_OFFSET_X, 0u);
    sor2_w32(other + OBJ_SPEED_Z, sor2_r32(self + OBJ_SPEED_Z));
    sor2_w16(other + OBJ_SPEED_Z, (uint16_t)(sor2_r16(other + OBJ_SPEED_Z) + 2u));
    sor2_w16(other + OBJ_92, 3u);
    sor2_w16(other + OBJ_DAMAGE, 0x20u);
    or8(self + OBJ_FLAGS_49, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x10u);
    clear8(self + OBJ_FLAGS_49, 0x20u);
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    uint32_t vx = 0x00040000u;
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) vx = 0u - vx;
    sor2_w32(self + OBJ_SPEED_X, vx);
    set_anim(self, 0x30u);
    sor2_w16(self + OBJ_STATE, 0x2Eu);
    sor2_w16(self + OBJ_TIMER_50, 0x14u);
}
