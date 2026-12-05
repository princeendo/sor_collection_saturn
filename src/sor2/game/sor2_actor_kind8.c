/*
 * Enemy kinds 8 and $0A (M2.2b): the handlers that the enemy dispatcher
 * ($00DD9E) reaches through their state table at $013A5A (a long a state,
 * slot state / 2 - 1), and the item ($3E) they throw.
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_TAG = 0x0Au,       /* word: an item's picture */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 4 */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_HEIGHT = 0x28u,    /* word */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* bit 0: holds an item (+$34); 7 */
    OBJ_LINKED = 0x34u,    /* long: the linked object */
    OBJ_HELD = 0x38u,      /* word: the held item's kind */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Z = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7 */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_OFFSET_Y = 0x5Eu,  /* long: the height above the shadow */
    OBJ_BOX_66 = 0x66u,    /* word */
    OBJ_BOX_68 = 0x68u,    /* word */
    OBJ_BOX_6A = 0x6Au,    /* word */
    OBJ_TIMER_72 = 0x72u,  /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 4: no move by speed ($00EDDC) after the handler */
    ITEMS = 0xFFFFF700u,   /* six item objects, $80 apart */
    ITEM_STRIDE = 0x80u,
    ITEM_COUNT = 6u,
    ITEM_KIND_4E = 0x4Eu,
    KNIFE_KIND = 0x3Eu,
    KNIFE_TAG = 0x022Eu,
    THROW_RANGE_X = 0x50u, /* |dX| up to this to throw */
    OBJ_CROUCH = 0xD0u,    /* word: frames left crouching */
    OBJ_WAIT = 0xD4u,      /* word */
    HOLD_RANGE_X = 0x78u,  /* |dX| up to this to wield an item where it stands */
    HELD_KIND = 0x3Cu,
    HELD_TAG = 0x0220u,
    LEAP_WAIT = 0x3Cu,     /* +$D4 after a leap: this plus a random below it */
    LEAP_CROUCH = 0x28u,   /* +$D0 after a leap */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $014136
 *
 * Of the six item objects at $FFF700, the one in play (state word nonzero)
 * of kind $4E with the least shadow X long +$20 (unsigned; the last on a
 * tie). Unless none is found or that long is negative, the item goes to
 * state 6 with animation 2, its shadow Y +$24 moves by its +$5E, and it is
 * sent up: X speed +$2A $60000, Z speed +$2E and +$5E $FFFC0000. Its one
 * caller ($0140FE, in kind 8's $01409A) reads no register it leaves.
 */
void sor2_launch_item_4e(void) {
    uint32_t best = 0xFFFFFFFFu;
    uint32_t item = 0u;
    for (uint32_t obj = ITEMS; obj < ITEMS + ITEM_COUNT * ITEM_STRIDE; obj += ITEM_STRIDE) {
        if (sor2_r16(obj + OBJ_STATE) == 0u || sor2_r16(obj + OBJ_KIND) != ITEM_KIND_4E) continue;
        const uint32_t x = sor2_r32(obj + OBJ_SHADOW_X);
        if (best < x) continue;
        best = x;
        item = obj;
    }
    if ((best & 0x80000000u) != 0u) return;
    sor2_w16(item + OBJ_STATE, 6u);
    sor2_w16(item + OBJ_ANIM, 2u);
    sor2_w32(item + OBJ_SHADOW_Y, sor2_r32(item + OBJ_SHADOW_Y) + sor2_r32(item + OBJ_OFFSET_Y));
    sor2_w32(item + OBJ_SPEED_X, 0x00060000u);
    sor2_w32(item + OBJ_SPEED_Z, 0xFFFC0000u);
    sor2_w32(item + OBJ_OFFSET_Y, 0xFFFC0000u);
}

/*
 * @routine $01429E
 *
 * Set up the item `obj` (A0) that `self` (A2) has taken to hold: +$49 =
 * $80, +$1E = $1C, placed at self's shadow with no offset ($010FC8),
 * animation 0 facing as self ($011004), state 2, +$66, +$68 and +$6A 8,
 * bits 7 and 0 of +$32 set, +$72 3 and height +$28 $18. Its callers
 * ($013B9E, $01412A, and $014298 falls into it) read A0, which it keeps,
 * and nothing else.
 */
void sor2_hold_item(uint32_t obj, uint32_t self) {
    sor2_w8(obj + OBJ_FLAGS_49, 0x80u);
    sor2_w8(obj + OBJ_VISIBLE, 0x1Cu);
    sor2_place_at_shadow(obj, self, 0u, 0u);
    (void)sor2_anim_with_facing(obj, self, 0u);
    sor2_w16(obj + OBJ_STATE, 2u);
    sor2_w16(obj + OBJ_BOX_66, 8u);
    sor2_w16(obj + OBJ_BOX_68, 8u);
    sor2_w16(obj + OBJ_BOX_6A, 8u);
    sor2_w8(obj + OBJ_FLAGS_32, (uint8_t)(sor2_r8(obj + OBJ_FLAGS_32) | 0x81u));
    sor2_w16(obj + OBJ_TIMER_72, 3u);
    sor2_w16(obj + OBJ_HEIGHT, 0x18u);
}

/* $0140B8: stop moving by speed this frame (no throw). */
static void no_throw(uint32_t self) {
    sor2_w8(self + OBJ_VISIBLE, (uint8_t)(sor2_r8(self + OBJ_VISIBLE) & ~0x10u));
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
}

/*
 * @routine $014104
 *
 * `self` (A2) takes an item to throw: a free item object ($010F6C) linked both ways
 * through +$34, bit 0 of +$32 set, +$38 and the item's kind $3E, its
 * picture +$0A $022E, held ($01429E) with +$66 $18. With no free item, bit
 * 4 of +$1E is cleared and bit 4 of +$DE set ($0140B8). Its one caller
 * ($0140C6) reads no register it leaves.
 */
void sor2_kind8_take_item(uint32_t self) {
    const sor2_slot_t slot = sor2_take_item_slot();
    if (!slot.found) {
        no_throw(self);
        return;
    }
    const uint32_t obj = slot.obj;
    sor2_w32(self + OBJ_LINKED, obj);
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(sor2_r8(self + OBJ_FLAGS_32) | 0x01u));
    sor2_w16(self + OBJ_HELD, KNIFE_KIND);
    sor2_w32(obj + OBJ_LINKED, self);
    sor2_w16(obj + OBJ_KIND, KNIFE_KIND);
    sor2_w16(obj + OBJ_TAG, KNIFE_TAG);
    sor2_hold_item(obj, self);
    sor2_w16(obj + OBJ_BOX_66, 0x18u);
}

/*
 * @routine $01409A
 *
 * State $1C of kinds 8 and $0A (table $013A5A): bit 7 of +$49 cleared.
 * With a target ($00F234) no more than $50 away in X and `self` (A2) on
 * the screen's width ($01A94C), it takes an item ($014104), sets bit 4 of
 * +$1E and bit 7 of +$49, clears bit 0 of +$DE, leaps back (Z speed $FFFC0000,
 * X speed $FFFE0000) with animation $40 in state $20, and launches an item of
 * kind $4E ($014136). Otherwise it stays still this frame ($0140B8). The
 * dispatcher reads no register it leaves.
 */
void sor2_kind8_throw_state(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & 0x7Fu));
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found || t.dx > THROW_RANGE_X || sor2_off_screen_x(self)) {
        no_throw(self);
        return;
    }
    sor2_kind8_take_item(self);
    sor2_w8(self + OBJ_VISIBLE, (uint8_t)(sor2_r8(self + OBJ_VISIBLE) | 0x10u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFC0000u);
    sor2_w32(self + OBJ_SPEED_X, 0xFFFE0000u);
    set_anim(self, 0x40u);
    sor2_w16(self + OBJ_STATE, 0x20u);
    sor2_launch_item_4e();
}

/*
 * @routine $014194
 *
 * State $20 of kinds 8 and $0A (table $013A5A), the leap: the hit and held
 * reactions first ($00541A, $00552C; either taken ends the frame). +$40
 * takes the X speed; the height +$5E moves by the Z speed +$2E, which
 * gains $4000. Once the Z speed is not negative and the height not
 * negative, it lands: +$44, +$5E and +$5A cleared, state 2, animation 0.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind8_leap_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_OFFSET_Y, sor2_r32(self + OBJ_OFFSET_Y) + sor2_r32(self + OBJ_SPEED_Z));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z) + 0x4000u;
    sor2_w32(self + OBJ_SPEED_Z, vz);
    if ((vz & 0x80000000u) != 0u || (sor2_r32(self + OBJ_OFFSET_Y) & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_LAST_SPEED_Z, 0u);
    sor2_w32(self + OBJ_OFFSET_Y, 0u);
    sor2_w32(self + OBJ_OFFSET_X, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
    set_anim(self, 0u);
}

/*
 * @routine $0141E2
 *
 * State $22 of kinds 8 and $0A (table $013A5A), wielding an item:
 * animation $38 and the hit and held reactions first ($00541A, $00552C;
 * either taken ends the frame). With +$D4 zero it looks for its
 * target ($00F234; none: animation 0, done); within $78 across it sets
 * +$D4 to 1; farther, it adds half of $00F618's aim to its speeds, +$D4
 * becomes $3C plus a random below $3C and +$D0 becomes $28. Then while +$D0 counts down
 * it crouches (animation $36); at zero +$D4 counts down, +$40 and +$44
 * take the speeds, and holding an item (bit 0 of +$32) it attacks with it
 * ($004FB2 with D3.B: the target's |dY| from $00F234 when it looked this
 * frame, else the dispatcher's D3.B `d3`); not holding one it takes an
 * item ($3C, picture $0220) to hold ($010F6C, $01429E; none: animation
 * 0). $013AB2 jumps here; the dispatcher reads no register it leaves.
 */
void sor2_kind8_wield_state(uint32_t self, uint8_t d3) {
    set_anim(self, 0x38u);
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_r16(self + OBJ_WAIT) == 0u) {
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found) {
            set_anim(self, 0x00u);
            return;
        }
        d3 = (uint8_t)t.dy;
        if (t.dx > HOLD_RANGE_X) {
            const sor2_pos_t aim = sor2_aim_at(self, t.target, t.dirs);
            sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + (uint32_t)((int32_t)aim.x >> 1));
            sor2_w32(self + OBJ_SPEED_Z, sor2_r32(self + OBJ_SPEED_Z) + (uint32_t)((int32_t)aim.y >> 1));
            sor2_w16(self + OBJ_WAIT, (uint16_t)(sor2_random_below(LEAP_WAIT) + LEAP_WAIT));
            sor2_w16(self + OBJ_CROUCH, LEAP_CROUCH);
        } else {
            sor2_w16(self + OBJ_WAIT, 1u);
        }
    }
    const uint16_t crouch = sor2_r16(self + OBJ_CROUCH);
    if (crouch != 0u) {
        sor2_w16(self + OBJ_CROUCH, (uint16_t)(crouch - 1u));
        set_anim(self, 0x36u);
        return;
    }
    sor2_w16(self + OBJ_WAIT, (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u));
    sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_LAST_SPEED_Z, sor2_r32(self + OBJ_SPEED_Z));
    if ((sor2_r8(self + OBJ_FLAGS_32) & 0x01u) != 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    const sor2_slot_t slot = sor2_take_item_slot();
    if (!slot.found) {
        set_anim(self, 0x00u);
        return;
    }
    const uint32_t obj = slot.obj;
    sor2_w32(self + OBJ_LINKED, obj);
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(sor2_r8(self + OBJ_FLAGS_32) | 0x01u));
    sor2_w16(self + OBJ_HELD, HELD_KIND);
    sor2_w32(obj + OBJ_LINKED, self);
    sor2_w16(obj + OBJ_KIND, HELD_KIND);
    sor2_w16(obj + OBJ_TAG, HELD_TAG);
    sor2_hold_item(obj, self);
}
