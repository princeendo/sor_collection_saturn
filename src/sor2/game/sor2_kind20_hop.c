/*
 * Enemy kind $20 (M2.2c): handlers that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $0199C0, and a helper of them.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_SPEED_2A = 0x2Au,  /* long: the X speed of the hop */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 4: held; bit 5: holding */
    OBJ_WAIT = 0x4Au,      /* byte: frames to wait */
    OBJ_OFFSET_Y = 0x5Eu,  /* long: the height above the shadow */
    OBJ_TIMER_C0 = 0xC0u,  /* long */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* $01A2F8 (the tail $01A376 jumps to): animation 0, state 2, +$CE and
 * +$D0 cleared. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
}

/*
 * @routine $01A376
 *
 * State $20 of kind $20 (table $0199C0), a hop, with the dispatcher's
 * D3.B `d3` for the attack test. The hit and hold reactions first
 * ($00541A, $00552C; taken: nothing more); while +$4A is not 0 it counts
 * down and nothing more. Then the speeds +$2A and +$2E each grow by
 * $8000, the high word of +$2A moves the high word of +$40 (added facing
 * left, +$0F bit 0; subtracted facing right), +$2E is added to the height
 * +$5E. In the air (+$5E's high word negative) +$D0 = $14 and the attack
 * test ($004FB2). Landed: +$5E's high word = $FFFF, +$2A - $10000, and
 * +$D0 counts down; at 0 the speeds and height are cleared, +$C0 =
 * $70000 and it stands (animation 0, state 2, +$CE and +$D0 0). The
 * dispatcher reads no register it leaves.
 */
void sor2_kind20_hop(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_WAIT);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT, (uint8_t)(wait - 1u));
        return;
    }
    sor2_w32(self + OBJ_SPEED_2A, sor2_r32(self + OBJ_SPEED_2A) + 0x8000u);
    sor2_w32(self + OBJ_SPEED_Z, sor2_r32(self + OBJ_SPEED_Z) + 0x8000u);
    const uint16_t dx = sor2_r16(self + OBJ_SPEED_2A);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_SPEED_X, (uint16_t)(sor2_r16(self + OBJ_SPEED_X) + dx));
    } else {
        sor2_w16(self + OBJ_SPEED_X, (uint16_t)(sor2_r16(self + OBJ_SPEED_X) - dx));
    }
    sor2_w32(self + OBJ_OFFSET_Y, sor2_r32(self + OBJ_OFFSET_Y) + sor2_r32(self + OBJ_SPEED_Z));
    if ((sor2_r16(self + OBJ_OFFSET_Y) & 0x8000u) != 0u) {
        sor2_w16(self + OBJ_MOVE_D0, 0x14u);
        sor2_enemy_hit_test(self, d3);
        return;
    }
    sor2_w16(self + OBJ_OFFSET_Y, 0xFFFFu);
    sor2_w32(self + OBJ_SPEED_2A, sor2_r32(self + OBJ_SPEED_2A) - 0x00010000u);
    const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, left);
    if (left != 0u) return;
    sor2_w32(self + OBJ_SPEED_2A, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    sor2_w32(self + OBJ_OFFSET_Y, 0u);
    sor2_w32(self + OBJ_TIMER_C0, 0x00070000u);
    stand(self);
}

/*
 * @routine $01983E
 *
 * Kind $20 `self` (A2) lets go: bits 4 and 5 of +$49 cleared, then it
 * stands (animation 0, state 2, +$CE and +$D0 0). Its caller ($0198A8)
 * reads no register it leaves.
 */
void sor2_kind20_let_go(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x30u));
    stand(self);
}
