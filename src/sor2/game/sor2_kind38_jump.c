/*
 * SoR2 native game logic: enemy kind $26 (table $012948; M2.2c, Stage 4
 * on) jumping at the nearer player.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,        /* word */
    OBJ_ANIM = 0x0Eu,         /* word; bit 0: faces left */
    OBJ_16 = 0x16u,           /* word */
    OBJ_FRAME = 0x18u,        /* word: the animation's frame */
    OBJ_ANIM_END = 0x1Eu,     /* byte: bit 0, the animation ended */
    OBJ_SPEED_X = 0x2Au,      /* long */
    OBJ_SPEED_Y = 0x2Eu,      /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,     /* byte: bit 1, its attack hit */
    OBJ_HEIGHT = 0x5Eu,       /* long: 0 on the ground, negative above it */
    OBJ_RISE = 0xAAu,         /* long: the height's speed */
    OBJ_STEP = 0xCEu,         /* word: 0 take off, 1 in the air, 2 landing */
    OBJ_WAIT = 0xD0u,         /* word */
    JUMP_RISE = 0xFFFB0000u,
    GRAVITY = 0x4000u,
    JUMP_TIME = 0x29u,        /* frames the jump takes */
    NEAR = 0x1Cu,
    STATE_STAND = 0x02u,
    STATE_AGAIN_A = 0x24u,
    STATE_AGAIN_B = 0x26u,
    ANIM_AGAIN = 0x30u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* $0136E4: stand again (state 2). */
static void stand(uint32_t self) {
    sor2_w16(self + OBJ_STEP, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, STATE_STAND);
}

/* $013686: in the air, on frame 2 only: it moves (+$40 = +$2A) and falls
 * (gravity $4000 on +$AA); in the air it attacks ($004FB2, the
 * dispatcher's D3.B) and a hit sets step 2; landed, +$16 = 1 and the
 * height and moves are cleared. */
static void in_air(uint32_t self, uint8_t d3) {
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t rise = sor2_r32(self + OBJ_RISE);
    sor2_w32(self + OBJ_RISE, rise + GRAVITY);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + rise;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) != 0u) {
        sor2_enemy_hit_test(self, d3);
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) sor2_w16(self + OBJ_STEP, 2u);
        return;
    }
    sor2_w16(self + OBJ_16, 1u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
}

/*
 * @routine $0135F6
 *
 * Kind $26 jumping at the nearer player. The hit reaction first
 * ($00541A), the held one ($00552C) only on the ground (+$5E 0); either
 * taken ends the frame, as does the wait $0127B4 (+$4A counting down).
 * Then its step +$CE (the word offsets at $01361A): 0 takes off (rise
 * +$AA $FFFB0000, step 1) toward the player ($00F234: X and Y speeds
 * +$2A, +$2E = |dX| and |dY| / $29 as 16.16 ($01377A), negated toward
 * the left and above, facing it; with no player in play the original's
 * $FFFF distances and bits $0F); 1 in the air ($013686) until the
 * animation ends, then stands; 2 likewise, but at its end with a player
 * within $1C ($00F234, |dX| + |dY|) it goes again: state $26 or, by a
 * random number below $64 ($00F686) under $32, $24 (animation $30);
 * else it stands. The dispatcher reads no register it leaves.
 */
void sor2_kind38_jump_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_r32(self + OBJ_HEIGHT) == 0u && sor2_hold_reaction(self)) return;
    if (sor2_kind24_wait(self)) return;
    const uint16_t step = sor2_r16(self + OBJ_STEP);
    switch (step) {
    case 0u: {
        sor2_w32(self + OBJ_RISE, JUMP_RISE);
        sor2_w16(self + OBJ_STEP, 1u);
        const sor2_target_t t = sor2_pick_target(self);
        const uint16_t dx = t.found ? t.dx : 0xFFFFu;
        const uint16_t dy = t.found ? t.dy : 0xFFFFu;
        const uint16_t dirs = t.found ? t.dirs : 0x0Fu;
        uint32_t vx = sor2_kind26_ratio(dx, JUMP_TIME);
        if ((dirs & 1u) == 0u) vx = 0u - vx;
        sor2_w32(self + OBJ_SPEED_X, vx);
        uint32_t vy = sor2_kind26_ratio(dy, JUMP_TIME);
        if ((dirs & 2u) == 0u) vy = 0u - vy;
        sor2_w32(self + OBJ_SPEED_Y, vy);
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (dirs & 1u)));
        return;
    }
    case 1u:
        if ((sor2_r8(self + OBJ_ANIM_END) & 1u) != 0u) {
            stand(self);
            return;
        }
        in_air(self, d3);
        return;
    case 2u: {
        if ((sor2_r8(self + OBJ_ANIM_END) & 1u) == 0u) {
            in_air(self, d3);
            return;
        }
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dist > NEAR) {
            stand(self);
            return;
        }
        sor2_w16(self + OBJ_STEP, 0u);
        const uint8_t r = (uint8_t)sor2_random_below8(0x64u);
        sor2_w16(self + OBJ_STATE, r < 0x32u ? STATE_AGAIN_A : STATE_AGAIN_B);
        set_anim(self, ANIM_AGAIN);
        return;
    }
    default: {
        /* The original jumps through a word past its three-entry table. */
        const uint32_t at = 0x01361Au + (uint32_t)(uint16_t)(step * 2u);
        sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
        return;
    }
    }
}
