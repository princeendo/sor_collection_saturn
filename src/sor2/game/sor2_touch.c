/*
 * Touch tests between objects (M2.2b).
 */
#include "sor2_game.h"

enum {
    OBJ_X = 0x02u,          /* the X position */
    OBJ_Y = 0x06u,          /* the Y position */
    OBJ_FRAME_16 = 0x16u,   /* word */
    OBJ_DAMAGE = 0x28u,     /* word: a thrown object's damage */
    OBJ_THROWER = 0x34u,    /* long: who threw it */
    OBJ_FREEZE = 0x4Au,     /* byte: frames to wait */
    OBJ_HALF_HEIGHT = 0x68u, /* half the object's height */
    OBJ_6C = 0x6Cu,         /* word */
    OBJ_6E = 0x6Eu,         /* word */
    OBJ_70 = 0x70u,         /* word */
    OBJ_8E = 0x8Eu,         /* word */
    OBJ_HITTER = 0x86u,     /* long: who hit it (the same word as +$86 held) */
    PLAYER2 = 0xFFFFF000u,
    GAME_MODE = 0xFFFFFC18u, /* word: 2, the duel */
    SOUND_THROWN_HIT = 0x042Fu,
    OBJ_FLAGS_32 = 0x32u,   /* bit 6: can be touched */
    OBJ_FLAGS_48 = 0x48u,   /* bit 7: touches nothing */
    OBJ_FLAGS_49 = 0x49u,   /* bit 7: in play; 4: held; 5: holding; 0: see $0052B4 */
    OBJ_FACING = 0x0Fu,     /* bit 0: faces left */
    OBJ_TIMER_50 = 0x50u,   /* nonzero: cannot be grabbed */
    OBJ_HEIGHT = 0x5Eu,     /* nonzero: off the ground */
    OBJ_HOLDING = 0x86u,    /* long: the object held */
    OBJ_HELD_BY = 0x8Au,    /* long: the object holding it */
    GRAB_FIRST = 0xFFFFEF00u, /* the eight large objects, $100 apart */
    GRAB_COUNT = 8u,
    GRAB_SIZE = 0x100u,
    OBJ_DEPTH = 0x24u,      /* the depth (Y) position */
    OBJ_HALF_WIDTH = 0x66u, /* half the object's width */
    OBJ_HALF_DEPTH = 0x6Au, /* half the object's depth */
    TOUCH_FIRST = 0xFFFFF700u, /* the six objects $FFF700-$FFF9FF, $80 apart */
    TOUCH_COUNT = 6u,
    OBJ_SIZE = 0x80u,
};

/*
 * @routine $0053EA
 *
 * Do objects a (A2) and b (A3) overlap in depth? With
 *   d = (a.depth + a.half) - (b.depth - b.half)   (16 bits)
 * true (the original's C set) when d is not negative and, as a signed
 * word, at most 2 * (a.half + b.half). Its callers ($004B18 and four
 * others) test C; the data registers it leaves (D0-D3) are not returned.
 */
bool sor2_depth_overlap(uint32_t a, uint32_t b) {
    const uint16_t a_half = sor2_r16(a + OBJ_HALF_DEPTH);
    const uint16_t top = (uint16_t)(a_half + sor2_r16(a + OBJ_DEPTH));
    const uint16_t b_half = sor2_r16(b + OBJ_HALF_DEPTH);
    const uint16_t bottom = (uint16_t)(sor2_r16(b + OBJ_DEPTH) - b_half);
    const uint16_t d = (uint16_t)(top - bottom);
    if ((d & 0x8000u) != 0u) {
        return false;
    }
    const uint16_t limit = (uint16_t)((uint16_t)(b_half * 2u) + (uint16_t)(a_half * 2u));
    return (int16_t)d <= (int16_t)limit;
}

/*
 * @routine $004B18
 *
 * The first of the six objects at $FFF700 that `self` (A2) touches, or 0
 * (the original's C clear; its A3 is then not read). None when self is at
 * or above $FFF700 (an unsigned compare of the sign-extended address) or
 * has bit 7 of +$48 set. An object o is touched when it has bit 6 of +$32
 * and bit 7 of +$49, overlaps self in depth ($0053EA), and with
 *   d = (o.x + o.half_width) - (self.x - self.half_width)   (16 bits)
 * d is not negative and d - 2 * (self.half_width + o.half_width) is (the
 * original's BPL: bit 15 of the difference, not a signed compare).
 */
uint32_t sor2_find_touching(uint32_t self) {
    uint8_t d3 = 0u;
    return sor2_find_touching_d3(self, &d3);
}

/* $0053EA leaves D3.W = a's +$6A, doubled when its d is not negative. */
static uint8_t depth_overlap_d3(uint32_t a, uint32_t b) {
    const uint16_t a_half = sor2_r16(a + OBJ_HALF_DEPTH);
    const uint16_t d = (uint16_t)((uint16_t)(a_half + sor2_r16(a + OBJ_DEPTH)) -
                                  (uint16_t)(sor2_r16(b + OBJ_DEPTH) - sor2_r16(b + OBJ_HALF_DEPTH)));
    return (uint8_t)((d & 0x8000u) != 0u ? a_half : a_half * 2u);
}

uint32_t sor2_find_touching_d3(uint32_t self, uint8_t *d3) {
    if (self >= TOUCH_FIRST || (sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        return 0u;
    }
    const uint16_t s_half = sor2_r16(self + OBJ_HALF_WIDTH);
    const uint16_t s_left = (uint16_t)(sor2_r16(self + OBJ_X) - s_half);
    uint32_t other = TOUCH_FIRST;
    for (unsigned i = 0; i < TOUCH_COUNT; i++, other += OBJ_SIZE) {
        if ((sor2_r8(other + OBJ_FLAGS_32) & 0x40u) == 0u || (sor2_r8(other + OBJ_FLAGS_49) & 0x80u) == 0u) {
            continue;
        }
        *d3 = depth_overlap_d3(self, other);
        if (!sor2_depth_overlap(self, other)) continue;
        const uint16_t o_half = sor2_r16(other + OBJ_HALF_WIDTH);
        const uint16_t d = (uint16_t)((uint16_t)(sor2_r16(other + OBJ_X) + o_half) - s_left);
        if ((d & 0x8000u) != 0u) {
            continue;
        }
        const uint16_t limit = (uint16_t)((uint16_t)(s_half + s_half) + o_half + o_half);
        if (((uint16_t)(d - limit) & 0x8000u) != 0u) {
            return other;
        }
    }
    return 0u;
}

/*
 * @routine $0052B4
 *
 * The first of the eight large objects at $FFEF00 that `self` (A2) can
 * grab, or 0 (none; the original then leaves A3 = $FFFFF700). An object o
 * other than self can be grabbed when its +$50 and +$5E are zero, bit 7 of
 * +$49 is set and bits 4 and 5 clear, it overlaps self in depth ($0053EA),
 * and with d = self.x - (o.x - o.half_width) (16 bits) d is not negative
 * and d - 2 * o.half_width is (the original's BPL). The grab: o's +$49
 * bit 0 set when self faces right (bit 0 of +$0F clear), else cleared;
 * self's +$49 bit 5 and o's bit 4 set; self's +$86 = o, o's +$8A = self,
 * self's +$8A and o's +$86 cleared. Its callers ($00BD06 and others) use
 * no register at the call; what it leaves for theirs is not returned.
 */
uint32_t sor2_find_grab(uint32_t self) {
    uint32_t other = GRAB_FIRST;
    for (unsigned i = 0; i < GRAB_COUNT; i++, other += GRAB_SIZE) {
        const uint8_t flags = sor2_r8(other + OBJ_FLAGS_49);
        if (other == self || sor2_r16(other + OBJ_TIMER_50) != 0u || (flags & 0x80u) == 0u ||
            (flags & 0x30u) != 0u || sor2_r16(other + OBJ_HEIGHT) != 0u || !sor2_depth_overlap(self, other)) {
            continue;
        }
        const uint16_t half = sor2_r16(other + OBJ_HALF_WIDTH);
        const uint16_t d = (uint16_t)(sor2_r16(self + OBJ_X) - (uint16_t)(sor2_r16(other + OBJ_X) - half));
        if ((d & 0x8000u) != 0u || ((uint16_t)(d - (uint16_t)(half + half)) & 0x8000u) == 0u) {
            continue;
        }
        uint8_t o49 = (uint8_t)(sor2_r8(other + OBJ_FLAGS_49) & ~0x01u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) o49 |= 0x01u;
        sor2_w8(other + OBJ_FLAGS_49, o49);
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x20u));
        sor2_w8(other + OBJ_FLAGS_49, (uint8_t)(sor2_r8(other + OBJ_FLAGS_49) | 0x10u));
        sor2_w32(self + OBJ_HOLDING, other);
        sor2_w32(self + OBJ_HELD_BY, 0u);
        sor2_w32(other + OBJ_HELD_BY, self);
        sor2_w32(other + OBJ_HOLDING, 0u);
        return other;
    }
    return 0u;
}

/*
 * @routine $004B92
 *
 * A thrown object `self` (A2) against the large objects from $FFEF00
 * ($100 apart): the two players when bit 1 of its +$32 is set (thrown by
 * an enemy), else eight (the players and six enemies). The first one hit
 * ends the test. Skipped: its thrower +$34, one with +$50 not 0 or bit 7
 * of +$49 clear, one not overlapping in depth ($0053EA). In X, with
 *   d = (o.x + o.half_width) - (self.x - self.half_width)   (16 bits)
 * d must not be negative (bit 15) and d - 2 * (self.half + o.half) must
 * be (bit 15); in Y the same with +$06 and +$68 (the half height), where
 * the limit is 2 * self.half + o.half, and + o.half more when o's height
 * word +$5E is 0. A hit: o's +$49 bit 2 set; the damage +$28, quartered
 * (signed) and stored when not the duel and both o and the thrower are
 * players (at most $FFF000, unsigned); n = ((damage & $7F) >> 2) + 4, at
 * most 8, added to both +$16 and stored in both +$4A (bytes) and in o's
 * +$8E; o's +$49 bit 0 set when self faces right (+$0F bit 0 clear),
 * cleared otherwise, and bit 6 set; self's +$49 bit 3 set, +$6C = $0703,
 * +$6E and +$70 cleared; o's hitter +$86 = the thrower; sound $042F. Its
 * callers ($010E82 and others) read no register it leaves.
 */
void sor2_thrown_hit_test(uint32_t self) {
    const uint16_t count = (sor2_r8(self + OBJ_FLAGS_32) & 0x02u) != 0u ? 2u : 8u;
    uint32_t o = GRAB_FIRST;
    for (unsigned i = 0; i < count; i++, o += GRAB_SIZE) {
        if (sor2_r32(self + OBJ_THROWER) == o || sor2_r16(o + OBJ_TIMER_50) != 0u ||
            (sor2_r8(o + OBJ_FLAGS_49) & 0x80u) == 0u || !sor2_depth_overlap(self, o)) {
            continue;
        }
        const uint16_t s_half_x = sor2_r16(self + OBJ_HALF_WIDTH);
        const uint16_t o_half_x = sor2_r16(o + OBJ_HALF_WIDTH);
        uint16_t d = (uint16_t)((uint16_t)(sor2_r16(o + OBJ_X) + o_half_x) - (uint16_t)(sor2_r16(self + OBJ_X) - s_half_x));
        if ((d & 0x8000u) != 0u) continue;
        uint16_t limit = (uint16_t)((uint16_t)(s_half_x + s_half_x) + o_half_x + o_half_x);
        if (((uint16_t)(d - limit) & 0x8000u) == 0u) continue;
        const uint16_t s_half_y = sor2_r16(self + OBJ_HALF_HEIGHT);
        const uint16_t o_half_y = sor2_r16(o + OBJ_HALF_HEIGHT);
        d = (uint16_t)((uint16_t)(sor2_r16(o + OBJ_Y) + o_half_y) - (uint16_t)(sor2_r16(self + OBJ_Y) - s_half_y));
        if ((d & 0x8000u) != 0u) continue;
        limit = (uint16_t)((uint16_t)(s_half_y + s_half_y) + o_half_y);
        if (sor2_r16(o + OBJ_HEIGHT) == 0u) limit = (uint16_t)(limit + o_half_y);
        if (((uint16_t)(d - limit) & 0x8000u) == 0u) continue;
        sor2_w8(o + OBJ_FLAGS_49, (uint8_t)(sor2_r8(o + OBJ_FLAGS_49) | 0x04u));
        uint16_t n = sor2_r16(self + OBJ_DAMAGE);
        if (sor2_r16(GAME_MODE) != 2u && o <= PLAYER2 && sor2_r32(self + OBJ_THROWER) <= PLAYER2) {
            n = (uint16_t)((int16_t)n >> 2);
            sor2_w16(self + OBJ_DAMAGE, n);
        }
        n = (uint16_t)(((n & 0x7Fu) >> 2) + 4u);
        if (n > 8u) n = 8u;
        sor2_w16(self + OBJ_FRAME_16, (uint16_t)(sor2_r16(self + OBJ_FRAME_16) + n));
        sor2_w16(o + OBJ_FRAME_16, (uint16_t)(sor2_r16(o + OBJ_FRAME_16) + n));
        sor2_w8(self + OBJ_FREEZE, (uint8_t)n);
        sor2_w8(o + OBJ_FREEZE, (uint8_t)n);
        uint8_t f = (uint8_t)(sor2_r8(o + OBJ_FLAGS_49) & ~0x01u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) f |= 0x01u;
        sor2_w8(o + OBJ_FLAGS_49, f);
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x08u));
        sor2_w8(o + OBJ_FLAGS_49, (uint8_t)(sor2_r8(o + OBJ_FLAGS_49) | 0x40u));
        sor2_w16(self + OBJ_6C, 0x0703u);
        sor2_w16(o + OBJ_8E, n);
        sor2_w16(self + OBJ_6E, 0u);
        sor2_w16(self + OBJ_70, 0u);
        sor2_w32(o + OBJ_HITTER, sor2_r32(self + OBJ_THROWER));
        sor2_sound_request(SOUND_THROWN_HIT);
        return;
    }
}
