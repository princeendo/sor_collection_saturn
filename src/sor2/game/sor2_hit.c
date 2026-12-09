/*
 * Hit tests: an attack or a thrown object against the other objects (M2.2b).
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,        /* word: the state ($0A: thrown) */
    OBJ_X = 0x02u,            /* word */
    OBJ_Y = 0x06u,            /* word: the screen height of the feet */
    OBJ_KIND = 0x0Cu,         /* word */
    OBJ_ANIM = 0x0Eu,         /* word; bit 0 (byte +$0F): the facing (set: the attack reaches +X) */
    OBJ_FACING = 0x0Fu,
    OBJ_FRAME_TIMER = 0x16u,  /* word */
    OBJ_DEPTH = 0x24u,        /* word */
    OBJ_ATTACK_Z = 0x28u,     /* word: the attack's power; bit 15 knocks down */
    OBJ_FLAGS_32 = 0x32u,     /* bit 6: can be hit (the six small objects) */
    OBJ_FLAGS_48 = 0x48u,     /* bit 0: hits on it get the special spark and sound */
    OBJ_FLAGS_49 = 0x49u,     /* bit 0 side hit from, 1 hit something, 2 was hit,
                                 3 landed a hit, 6 knocked down, 7 in play */
    OBJ_FREEZE = 0x4Au,       /* byte: hit-stop frames */
    OBJ_TIMER_50 = 0x50u,     /* word: nonzero: cannot be hit */
    OBJ_HEIGHT = 0x5Eu,       /* word: nonzero: off the ground */
    OBJ_ATTACK_X = 0x62u,     /* word: the attack's reach in X */
    OBJ_ATTACK_Y = 0x64u,     /* word: the attack's reach in height */
    OBJ_HALF_WIDTH = 0x66u,   /* word */
    OBJ_TALL = 0x68u,         /* word: the object's height */
    OBJ_SPARK = 0x6Cu,        /* word: the hit spark */
    OBJ_SPARK_X = 0x6Eu,      /* word */
    OBJ_SPARK_Y = 0x70u,      /* word */
    OBJ_HOLDING = 0x86u,      /* long: the object held */
    OBJ_HELD_BY = 0x8Au,      /* long: the object holding it (or that threw it) */
    OBJ_DAMAGE = 0x8Eu,       /* word: damage taken */
    LARGE_FIRST = 0xFFFFEF00u, /* the eight large objects, $100 apart */
    LARGE_COUNT = 8u,
    LARGE_SIZE = 0x100u,
    SMALL_FIRST = 0xFFFFF700u, /* the six small objects, $80 apart */
    SMALL_COUNT = 6u,
    SMALL_SIZE = 0x80u,
    PLAYERS_TO = 0xFFFFF000u,  /* the two players, $FFEF00 and $FFF000 */
    MODE_FC18 = 0xFFFC18u,     /* word: 2: hits on players keep their power */
    HIT_POINTS = 0x004F75u,    /* the end of the points per power: +$28 & $3C */
    SOUND_SPECIAL_HIT = 0x042Au,
    SOUND_SMALL_HIT = 0x0203u,
    SOUND_THROWN_HIT = 0x0425u,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void add16(uint32_t addr, uint16_t v) { sor2_w16(addr, (uint16_t)(sor2_r16(addr) + v)); }

/*
 * The attack's X span of `self` from its X: the start offset (the
 * original's D1.W) and length (D3.W) from the reach +$62, and in *side
 * (D5 bit 0) the side the target is hit from, as the original sets them:
 * a negative reach turns the attack round.
 */
static uint16_t attack_span(uint32_t self, uint8_t *side, uint16_t *len) {
    uint16_t reach = sor2_r16(self + OBJ_ATTACK_X);
    const bool back = (reach & 0x8000u) != 0u;
    uint16_t start;
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
        *side &= (uint8_t)~0x01u;
        start = reach;
        if (back) {
            reach = (uint16_t)(0u - reach);
            start = 0u;
            *side ^= 0x01u;
        }
    } else {
        *side |= 0x01u;
        start = 0u;
        if (back) {
            reach = (uint16_t)(0u - reach);
            start = reach;
            *side ^= 0x01u;
        }
    }
    *len = reach;
    return start;
}

/*
 * Does the span (start, len) from self's X reach `other` in X? With
 *   d = (start + self.x) - (other.x - other.half_width)
 * d must not be negative (bit 15) and d - (2 * other.half_width + len)
 * must be (the original's BPL after CMP reads N alone, D-103).
 */
static bool x_reach(uint32_t self, uint32_t other, uint16_t start, uint16_t len) {
    const uint16_t half = sor2_r16(other + OBJ_HALF_WIDTH);
    const uint16_t d = (uint16_t)(start + sor2_r16(self + OBJ_X) - (uint16_t)(sor2_r16(other + OBJ_X) - half));
    if ((d & 0x8000u) != 0u) return false;
    const uint16_t limit = (uint16_t)(half + half + len);
    return ((uint16_t)(d - limit) & 0x8000u) != 0u;
}

/*
 * @routine $004CBE
 *
 * The hit test of the attacking object `self` (A2). Its attack box comes
 * from $0048E6 (with the caller's D3.B, `d3`, as its height when the frame
 * has no box). With a box, each in-play large object at $FFEF00 (not self,
 * +$50 clear) that overlaps self in depth ($0053EA) and in the box's X and
 * height spans is hit: its +$49 gets the side and bit 2, its hit-stop
 * +$4A and +$16 grow by (+$28 & $7F) / 4 + 4 (at most 8), its damage
 * +$8E is +$28 & $7F, self gets the spark (+$6C, $0303, $0703 from power
 * 8, $0B03 when the hit object's +$48 bit 0 is set) at its reach, the
 * hit sound (the box's, or $042A with that bit), points ($001BB8) and the
 * hit object as +$86 (a target self holds, or that holds self, is skipped
 * once self has +$49 bit 1). A hit on one of the two players ($FFEF00,
 * $FFF000) cuts self's power (+$28 = (+$28 asr 2) & $FF9F) unless
 * $FFFC18 is 2. Self then freezes for the last hit's frames and gets +$49
 * bit 1. Then the first of the six small objects at $FFF700 (+$32 bit 6,
 * in play, in depth and X) it reaches is hit for 6 frames with sound
 * $0203, and it returns. It leaves D6.W (sor2_hit_test_d6): the small
 * objects' DBF count, 5 - k on a hit on the k-th, else $FFFF; the jump
 * ($00C0F2) passes it on. Its other callers ($00AE96 and others, through
 * the state tables) read no register it leaves.
 */
uint16_t sor2_hit_test_d6(uint32_t self, uint8_t d3) {
    const sor2_attack_t box = sor2_attack_box(self, d3);
    uint16_t last = 0u; /* the original's D4.B, 0 (SF) until a hit */
    if ((box.reach_x | box.reach_y) != 0u) {
        for (uint32_t k = 0; k < LARGE_COUNT; k++) {
            const uint32_t other = LARGE_FIRST + k * LARGE_SIZE;
            if (other == self || sor2_r16(other + OBJ_TIMER_50) != 0u ||
                (sor2_r8(other + OBJ_FLAGS_49) & 0x80u) == 0u || !sor2_depth_overlap(self, other)) {
                continue;
            }
            uint8_t side = sor2_r8(other + OBJ_FLAGS_49);
            uint16_t len;
            const uint16_t start = attack_span(self, &side, &len);
            const uint16_t kind = sor2_r16(self + OBJ_KIND);
            const uint16_t anim = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0xFFFEu);
            if ((kind == 0u && anim == 0x52u) || (kind == 6u && anim == 0x32u)) side ^= 0x01u;
            if (!x_reach(self, other, start, len)) continue;

            const uint16_t y = (uint16_t)(sor2_r16(self + OBJ_Y) - sor2_r16(self + OBJ_ATTACK_Y));
            const uint16_t lift = sor2_r16(other + OBJ_HEIGHT);
            const uint16_t base = (uint16_t)(sor2_r16(self + OBJ_DEPTH) + lift);
            uint16_t top = base;
            if (lift != 0u) top = (uint16_t)(top - (uint16_t)(sor2_r16(other + OBJ_TALL) >> 1));
            if ((int16_t)y > (int16_t)top) continue;
            if ((int16_t)y < (int16_t)(uint16_t)(base - sor2_r16(other + OBJ_TALL))) continue;

            sor2_w8(other + OBJ_FLAGS_49, side);
            if ((sor2_r32(self + OBJ_HOLDING) == other || sor2_r32(other + OBJ_HELD_BY) == self) &&
                (sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) {
                continue;
            }
            or8(other + OBJ_FLAGS_49, 0x04u);
            uint16_t power = sor2_r16(self + OBJ_ATTACK_Z);
            if (sor2_r16(MODE_FC18) != 2u && other <= PLAYERS_TO) {
                power = (uint16_t)((uint16_t)((int16_t)power >> 2) & 0xFF9Fu);
                sor2_w16(self + OBJ_ATTACK_Z, power);
            }
            last = (uint16_t)(((power & 0x7Fu) >> 2) + 4u);
            if (last > 8u) last = 8u;
            add16(other + OBJ_FRAME_TIMER, last);
            sor2_w8(other + OBJ_FREEZE, (uint8_t)last);
            or8(self + OBJ_FLAGS_49, 0x08u);
            const uint16_t z = sor2_r16(self + OBJ_ATTACK_Z);
            if ((z & 0x8000u) != 0u) or8(other + OBJ_FLAGS_49, 0x40u);
            const uint16_t damage = (uint16_t)(z & 0x7Fu);
            sor2_w16(self + OBJ_SPARK, damage < 8u ? 0x0303u : 0x0703u);
            sor2_w16(other + OBJ_DAMAGE, damage);
            sor2_w16(self + OBJ_SPARK_X, sor2_r16(self + OBJ_ATTACK_X));
            sor2_w16(self + OBJ_SPARK_Y, sor2_r16(self + OBJ_ATTACK_Y));
            uint16_t sound = box.hit_sound;
            if ((sor2_r8(other + OBJ_FLAGS_48) & 0x01u) != 0u) {
                sor2_w16(self + OBJ_SPARK, 0x0B03u);
                sound = SOUND_SPECIAL_HIT;
            }
            sor2_sound_request(sound);
            sor2_add_score(self, HIT_POINTS + (sor2_r16(self + OBJ_ATTACK_Z) & 0x3Cu));
            sor2_w32(self + OBJ_HOLDING, other);
            sor2_w32(self + OBJ_HELD_BY, 0u);
            sor2_w32(other + OBJ_HELD_BY, self);
            sor2_w32(other + OBJ_HOLDING, 0u);
            if (sor2_r16(other + OBJ_HEIGHT) != 0u) or8(other + OBJ_FLAGS_49, 0x40u);
        }
    }
    if ((uint8_t)last != 0u) {
        add16(self + OBJ_FRAME_TIMER, last);
        sor2_w8(self + OBJ_FREEZE, (uint8_t)last);
        or8(self + OBJ_FLAGS_49, 0x02u);
    }
    for (uint32_t k = 0; k < SMALL_COUNT; k++) {
        const uint32_t other = SMALL_FIRST + k * SMALL_SIZE;
        if ((sor2_r8(other + OBJ_FLAGS_32) & 0x40u) == 0u || (sor2_r8(other + OBJ_FLAGS_49) & 0x80u) == 0u ||
            !sor2_depth_overlap(self, other)) {
            continue;
        }
        uint8_t side = sor2_r8(other + OBJ_FLAGS_49);
        uint16_t len;
        const uint16_t start = attack_span(self, &side, &len);
        sor2_w8(other + OBJ_FLAGS_49, side);
        if (!x_reach(self, other, start, len)) continue;
        or8(other + OBJ_FLAGS_49, 0x04u);
        add16(self + OBJ_FRAME_TIMER, 6u);
        add16(other + OBJ_FRAME_TIMER, 6u);
        sor2_w8(self + OBJ_FREEZE, 6u);
        sor2_w8(other + OBJ_FREEZE, 6u);
        or8(self + OBJ_FLAGS_49, 0x08u);
        sor2_w16(self + OBJ_SPARK, 0x0703u);
        sor2_w16(self + OBJ_SPARK_X, sor2_r16(self + OBJ_ATTACK_X));
        sor2_w16(self + OBJ_SPARK_Y, sor2_r16(self + OBJ_ATTACK_Y));
        sor2_sound_request(SOUND_SMALL_HIT);
        return (uint16_t)(SMALL_COUNT - 1u - k);
    }
    return 0xFFFFu;
}

void sor2_hit_test(uint32_t self, uint8_t d3) { (void)sor2_hit_test_d6(self, d3); }

/*
 * @routine $00513A
 *
 * The hit test of a thrown object `self` (A2), whose thrower is +$8A.
 * The first in-play large object at $FFEF00 (not self, not the thrower,
 * +$50 clear) it overlaps in depth ($0053EA), in X (2 * its half width
 * from its left edge) and in screen height (its +$68 from its +$06 less
 * that) is knocked down: +$49 bits 2 and 6 and the side self faces from
 * (bit 0), damage +$8E $10 ($20 when the thrower's kind is 0), 8
 * hit-stop frames (self too when its state is $0A), sound $0425, and the
 * thrower as its +$8A; then it returns. Failing that, the first of the six
 * small objects at $FFF700 it reaches is hit for 6 frames with sound
 * $0203. The thrower may be 0 (none): its kind is then the cartridge's
 * word at $00000C, as the original reads it. Its callers ($00D132, $00D356, $00EC9E, $00ED46) read no
 * register it leaves.
 */
void sor2_thrown_hit(uint32_t self) {
    for (uint32_t k = 0; k < LARGE_COUNT; k++) {
        const uint32_t other = LARGE_FIRST + k * LARGE_SIZE;
        if (other == self || sor2_r16(other + OBJ_TIMER_50) != 0u ||
            (sor2_r8(other + OBJ_FLAGS_49) & 0x80u) == 0u || !sor2_depth_overlap(self, other) ||
            sor2_r32(self + OBJ_HELD_BY) == other) {
            continue;
        }
        const uint16_t half = sor2_r16(other + OBJ_HALF_WIDTH);
        const uint16_t dx = (uint16_t)(sor2_r16(self + OBJ_X) - (uint16_t)(sor2_r16(other + OBJ_X) - half));
        if ((dx & 0x8000u) != 0u || ((uint16_t)(dx - (uint16_t)(half + half)) & 0x8000u) == 0u) continue;
        const uint16_t tall = sor2_r16(other + OBJ_TALL);
        const uint16_t dy = (uint16_t)(sor2_r16(self + OBJ_Y) - (uint16_t)(sor2_r16(other + OBJ_Y) - tall));
        if ((dy & 0x8000u) != 0u || ((uint16_t)(dy - tall) & 0x8000u) == 0u) continue;

        uint8_t f = (uint8_t)(sor2_r8(other + OBJ_FLAGS_49) & ~0x01u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) f |= 0x01u;
        sor2_w8(other + OBJ_FLAGS_49, (uint8_t)(f | 0x44u));
        const uint32_t thrower = sor2_r32(self + OBJ_HELD_BY);
        sor2_w16(other + OBJ_DAMAGE, sor2_be16(sor2_data(thrower + OBJ_KIND, 2u)) == 0u ? 0x20u : 0x10u);
        add16(other + OBJ_FRAME_TIMER, 8u);
        sor2_w8(other + OBJ_FREEZE, 8u);
        if (sor2_r16(self + OBJ_STATE) == 0x0Au) {
            add16(self + OBJ_FRAME_TIMER, 8u);
            sor2_w8(self + OBJ_FREEZE, 8u);
        }
        sor2_sound_request(SOUND_THROWN_HIT);
        sor2_w32(other + OBJ_HELD_BY, sor2_r32(self + OBJ_HELD_BY));
        sor2_w32(other + OBJ_HOLDING, 0u);
        return;
    }
    for (uint32_t k = 0; k < SMALL_COUNT; k++) {
        const uint32_t other = SMALL_FIRST + k * SMALL_SIZE;
        if ((sor2_r8(other + OBJ_FLAGS_32) & 0x40u) == 0u || (sor2_r8(other + OBJ_FLAGS_49) & 0x80u) == 0u ||
            !sor2_depth_overlap(self, other)) {
            continue;
        }
        const uint16_t o_half = sor2_r16(other + OBJ_HALF_WIDTH);
        const uint16_t s_half = sor2_r16(self + OBJ_HALF_WIDTH);
        const uint16_t d = (uint16_t)((uint16_t)(sor2_r16(other + OBJ_X) + o_half) -
                                      (uint16_t)(sor2_r16(self + OBJ_X) - s_half));
        if ((d & 0x8000u) != 0u) continue;
        const uint16_t limit = (uint16_t)(s_half + s_half + o_half + o_half);
        if (((uint16_t)(d - limit) & 0x8000u) == 0u) continue;
        or8(other + OBJ_FLAGS_49, 0x04u);
        add16(other + OBJ_FRAME_TIMER, 6u);
        sor2_w8(other + OBJ_FREEZE, 6u);
        if (sor2_r16(self + OBJ_STATE) == 0x0Au) {
            add16(self + OBJ_FRAME_TIMER, 6u);
            sor2_w8(self + OBJ_FREEZE, 6u);
        }
        uint8_t f = (uint8_t)(sor2_r8(other + OBJ_FLAGS_49) & ~0x01u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) f |= 0x01u;
        sor2_w8(other + OBJ_FLAGS_49, f);
        sor2_sound_request(SOUND_SMALL_HIT);
        return;
    }
}
