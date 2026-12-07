/*
 * Enemy kind $18 (24) (M2.2c): a handler that the enemy dispatcher
 * ($00DD9E) reaches through the kind's state table at $016B6A (a long a
 * state, slot state / 2 - 1), and the step of its slot chain, from
 * Stage 4 on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_POS_X = 0x02u,      /* a slot's long X */
    OBJ_POS_Y = 0x06u,      /* a slot's long Y */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_16 = 0x16u,         /* word */
    OBJ_FRAME = 0x18u,      /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown; 4: shown */
    OBJ_LINK = 0x1Fu,       /* byte: the next slot (signed index at $FFFA00) */
    OBJ_X = 0x20u,          /* long: the shadow's X */
    OBJ_Y = 0x24u,          /* long: the shadow's Y */
    OBJ_SPEED_X = 0x2Au,    /* long */
    OBJ_SPEED_Y = 0x2Eu,    /* long: the height's speed */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_FREEZE = 0x4Au,     /* byte: frames to wait */
    OBJ_HEIGHT = 0x5Eu,     /* long */
    OBJ_CE = 0xCEu,         /* word */
    OBJ_D0 = 0xD0u,         /* word */
    SLOTS = 0xFFFFFA00u,    /* $20 bytes a slot */
    SLOT_SPEEDS = 0xFFFFAF00u, /* added to a slot: its two speed longs */
    SLOT_Y_OFFSET = 0x00400000u, /* a slot's Y is the shadow's less this */
};

static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}
static bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }

/*
 * @routine $017274
 *
 * One step of the slot chain of `self` (A2): the slot that `obj` (A0)
 * links to by +$1F (at $FFFA00 + its signed byte * $20). When the slot is
 * shown (+$1E bit 4) and not at its animation's end (bit 0), its position
 * longs +$02 and +$06 move by the two speed longs at slot - $5100, self
 * takes them as its shadow (+$20, and +$24 = Y + $400000), moves in the
 * walkable area ($00EDDC), and the slot gets the result back (Y less
 * $400000); X clamped there (the original's D5.B) hides the slot (bit 4
 * cleared), as its animation's end does. Returns the slot (A0), which
 * the caller ($017244, six calls in a row) passes to the next call; it
 * reads no other register it leaves.
 */
uint32_t sor2_kind24_chain_step(uint32_t self, uint32_t obj) {
    const uint16_t index = (uint16_t)((uint16_t)(int16_t)(int8_t)sor2_r8(obj + OBJ_LINK) << 5);
    const uint32_t slot = SLOTS + (uint32_t)(int32_t)(int16_t)index;
    const uint8_t f = sor2_r8(slot + OBJ_FLAGS_1E);
    if ((f & 0x10u) == 0u) return slot;
    if ((f & 0x01u) == 0u) {
        const uint32_t speeds = slot + SLOT_SPEEDS;
        sor2_w32(slot + OBJ_POS_X, sor2_r32(slot + OBJ_POS_X) + sor2_r32(speeds));
        sor2_w32(slot + OBJ_POS_Y, sor2_r32(slot + OBJ_POS_Y) + sor2_r32(speeds + 4u));
        sor2_w32(self + OBJ_X, sor2_r32(slot + OBJ_POS_X));
        sor2_w32(self + OBJ_Y, sor2_r32(slot + OBJ_POS_Y) + SLOT_Y_OFFSET);
        const sor2_area_t a = sor2_move_in_area(self);
        sor2_w32(slot + OBJ_POS_X, sor2_r32(self + OBJ_X));
        sor2_w32(slot + OBJ_POS_Y, sor2_r32(self + OBJ_Y) - SLOT_Y_OFFSET);
        if (a.clamped == 0u) return slot;
    }
    sor2_w8(slot + OBJ_FLAGS_1E, (uint8_t)(sor2_r8(slot + OBJ_FLAGS_1E) & ~0x10u));
    return slot;
}

/* $0173C0: the move is over: animation | 0, state 2, +$CE and +$D0 cleared. */
static void done(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
}

/* $017320: at the animation's end the move is over; before it, the
 * attack's hit test ($004FB2 with the dispatcher's D3.B). */
static void attack_or_done(uint32_t self, uint8_t d3) {
    if (last_frame(self)) {
        done(self);
        return;
    }
    sor2_enemy_hit_test(self, d3);
}

/*
 * @routine $0173DC
 *
 * State $1A of kind $18 (table $016B6A), a leaping attack: the hit and
 * held reactions first ($00541A, $00552C; either taken ends the frame);
 * while +$4A is set it counts down. At the animation's end, with a
 * strict target ($00F342) within 7 in depth and more than $10 but at
 * most $46 across: animation | $3A, state $1C, +$CE and +$D0 cleared;
 * otherwise the move is over (animation | 0, state 2, +$CE, +$D0
 * cleared). Before it, on frame +$18 = 2 it flies: +$40 = X speed +$2A,
 * the height +$5E += Y speed +$2E (which gains $4000); landed (the height
 * long not negative), height and speeds cleared and +$16 = 1; still in
 * the air and not in state $1A (the state this table entry serves, so
 * not seen on the route), a target ($00F234) within 7 in depth and $6E
 * across starts the hop again (animation | $30, state $1A, nothing
 * more). Then the attack's hit test ($004FB2, `d3`: the dispatcher's
 * D3.B, or after the target check its D3.B). From $017320 on this is $0172EA's code (sor2_kind24_hop),
 * copied here as the guide's shared-tail rule asks. The dispatcher reads
 * no register it leaves.
 */
void sor2_kind18_leap_attack(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_FREEZE);
    if (wait != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));
        return;
    }
    if (last_frame(self)) { /* $01740E */
        const sor2_target_t t = sor2_pick_target_strict(self);
        if (!t.found || t.dy > 7u || t.dx > 0x46u || t.dx <= 0x10u) {
            done(self);
            return;
        }
        set_anim(self, 0x3Au);
        sor2_w16(self + OBJ_STATE, 0x1Cu);
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_D0, 0u);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) == 2u) { /* $017356 */
        sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
        const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
        sor2_w32(self + OBJ_SPEED_Y, speed + 0x00004000u);
        const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + speed;
        sor2_w32(self + OBJ_HEIGHT, height);
        if ((height & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_Y, 0u);
            sor2_w16(self + OBJ_16, 1u);
        } else if (sor2_r16(self + OBJ_STATE) != 0x1Au) { /* $017392 */
            const sor2_target_t t = sor2_pick_target(self);
            if (t.found && t.dy <= 7u && t.dx <= 0x6Eu) {
                set_anim(self, 0x30u);
                sor2_w16(self + OBJ_STATE, 0x1Au);
                return;
            }
            /* $004FB2 below then reads $00F234's D3.B: |dY|, or $FF
             * (no player in play), as in sor2_kind24_hop. */
            d3 = t.found ? (uint8_t)t.dy : 0xFFu;
        }
    }
    attack_or_done(self, d3);
}
