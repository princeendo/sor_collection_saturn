/*
 * Enemy kind $32 (state table $01F626, Stage 8, M2.2c-coverage): the
 * states that end its hold on a player: the hop back once the player is
 * thrown off (state $22) and the lift's end, the player over its head
 * (state $2C).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 */
    OBJ_FRAME = 0x18u,     /* word: the animation's frame */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_X = 0x20u,         /* long: X in the stage, 16.16 (its whole part a word) */
    OBJ_SPEED_Z = 0x2Eu,   /* long: the height's speed */
    OBJ_TIMER_3A = 0x3Au,  /* word */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 0 the hit side, 7 can be hit */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_72 = 0x72u,        /* word */
    OBJ_HELD = 0x86u,      /* long: the object it holds */
    OBJ_WAIT = 0xD0u,      /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    OBJ_WAIT_FE = 0xFEu,   /* byte: the level's wait */
    HOP_X = 0x00018000u,
    HOP_BACK_X = 0x00030000u,
    HOP_GRAVITY = 0x00004000u,
    LIFT_ANIM = 0x0008u,
    LIFT_STATE = 0x001Au,
    LIFT_WAIT = 0x0014u,
    PLACE_SAME = 0x005692u, /* words by kind + facing: X from the held, faced the same way */
    PLACE_OTHER = 0x00561Au, /* the same, faced the other way */
};

/*
 * @routine $01FD6E
 *
 * Kind $32's state $22, a hop back (set by $01FCFC): +$49 bit 7 cleared.
 * At the animation's end (+$1E bit 0) the height +$5E and +$DE bit 0 are
 * cleared and it is free again ($01FDCE). Otherwise up to frame 4 (+$18):
 * on any frame but 1, +$40 moves by $18000, $30000 back again when it
 * faces right (+$0F bit 0 clear); then the height +$5E moves by +$2E,
 * which grows by $4000, and when neither is negative afterwards the
 * height is 0. The dispatcher reads no register it leaves.
 */
void sor2_kind32_hop_back_state(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) != 0u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
        sor2_kind32_free_again(self);
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame > 4u) return;
    if (frame != 1u) {
        sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_MOVE_X) + HOP_X);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) {
            sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_MOVE_X) - HOP_BACK_X);
        }
    }
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
    const uint32_t next = vz + HOP_GRAVITY;
    sor2_w32(self + OBJ_SPEED_Z, next);
    if ((next & 0x80000000u) != 0u) return;
    if ((sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
}

/*
 * @routine $02034E
 *
 * Kind $32's state $2C, the player it holds (+$86) lifted over its head
 * (set by $0202D8): +$49 bit 7 of both cleared; nothing more until the
 * animation's end (+$1E bit 0). Then bit 7 of both set again, +$5A and
 * +$5E cleared, the animation 8 with its facing turned, state $1A, and
 * the held player's hit side (+$49 bit 0) turned. Faced the same way as
 * the player, the animation and state go up by 2 more (9 + ..., $1C),
 * the X table $005692, else $00561A: its X's whole part (+$20, a word)
 * becomes the player's plus the table's word at (facing + kind +$0C) *
 * 2; +$72 = 0, +$3A = $14 and +$D0 its level's wait (+$FE). The
 * dispatcher reads no register it leaves.
 */
void sor2_kind32_lifted_state(uint32_t self) {
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    sor2_w8(held + OBJ_FLAGS_49, (uint8_t)(sor2_r8(held + OBJ_FLAGS_49) & ~0x80u));
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) == 0u) return;
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w8(held + OBJ_FLAGS_49, (uint8_t)(sor2_r8(held + OBJ_FLAGS_49) | 0x80u));
    sor2_w32(self + OBJ_OFFSET_X, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(((sor2_r16(self + OBJ_ANIM) & 1u) | LIFT_ANIM) ^ 1u));
    sor2_w16(self + OBJ_STATE, LIFT_STATE);
    sor2_w8(held + OBJ_FLAGS_49, (uint8_t)(sor2_r8(held + OBJ_FLAGS_49) ^ 0x01u));
    uint32_t table;
    if (((sor2_r16(self + OBJ_ANIM) ^ sor2_r16(held + OBJ_ANIM)) & 1u) != 0u) {
        table = PLACE_OTHER;
    } else {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + 2u));
        sor2_w16(self + OBJ_STATE, (uint16_t)(sor2_r16(self + OBJ_STATE) + 2u));
        table = PLACE_SAME;
    }
    const uint16_t at = (uint16_t)(((sor2_r16(self + OBJ_ANIM) & 1u) + sor2_r16(self + OBJ_KIND)) * 2u);
    const uint16_t x = (uint16_t)(sor2_r16(held + OBJ_X) +
                                  sor2_be16(sor2_data((uint32_t)((int32_t)table + (int16_t)at), 2u)));
    sor2_w16(self + OBJ_X, x);
    sor2_w16(self + OBJ_72, 0u);
    sor2_w16(self + OBJ_TIMER_3A, LIFT_WAIT);
    sor2_w16(self + OBJ_WAIT, (uint16_t)sor2_r8(self + OBJ_WAIT_FE));
}
