/*
 * Electra (enemy kind $10, Stage 1 with Barbon), M2.2b: the handlers of
 * the kind's state table at $0158F8, which the enemy pass ($00DD8A)
 * indexes by the state word +$00 (state 2 is the first long). The sparks
 * her whip throws ($015F1A) are item objects of the same kind, in states
 * $20 and $22 of the table. All are data-pointer entries: the pass calls
 * them through the table (JSR (A0)) with the object in A2, and reads no
 * register or flag they leave.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word: the state, an index into the state table */
    OBJ_POS = 0x02u,       /* long X, long Y (+$06): the drawn position */
    OBJ_TILES = 0x0Au,     /* word: the tile base; bit 7 of its byte: priority */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 of the animation */
    OBJ_ANIM_ID = 0x10u,   /* word: the animation shown ($FFFF: restart) */
    OBJ_TICK = 0x16u,      /* word: the frame's tick */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended; bit 4 hides */
    OBJ_LINK = 0x1Fu,      /* byte: her first slot at $FFFA00 */
    OBJ_X = 0x20u,         /* long: the shadow X */
    OBJ_Y = 0x24u,         /* long: the shadow Y */
    OBJ_SPEED_KEEP = 0x2Au, /* long: the X speed kept */
    OBJ_RISE = 0x2Eu,      /* long: the height speed */
    OBJ_TIMER = 0x3Au,     /* word */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be hit */
    OBJ_WAIT = 0x4Au,      /* byte: ticks to wait */
    OBJ_SPARK_X = 0x5Au,   /* long: a spark's X speed */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height above the shadow (negative up) */
    OBJ_HIT = 0x86u,       /* long: the object she hit */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    OBJ_LEVEL = 0xDFu,     /* byte: the difficulty, 0-6 used */
    OBJ_ODDS = 0xE0u,      /* 32 bytes: odds and ranges ($00F0E0) */
    SLOTS = 0xFFFFFA00u,   /* the sprite slots, 32 bytes each */
    SPARK_REACH = 0x01E626u, /* words: n * n * $100 */
    ENEMY_FIRST = 0xFFFFF100u,
    CAMERA_X = 0xFFFFFC22u,   /* word */
    SECTION = 0xFFFFFC44u,    /* word: the stage section */
    SPAWN_NEXT = 0xFFFFFCD2u, /* long: the next enemy spawn record */
    SPAWN_OTHER = 0xFFFFFCD6u, /* long: the other spawn script's record */
    ODDS_TABLE = 0x0159CCu,   /* 32 bytes a level */
    SPARK_KIND = 0x10u,
    SOUND_JUMP = 0x0208u,
};

static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}

static void set_bit8(uint32_t addr, uint8_t m) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | m)); }
static void clear_bit8(uint32_t addr, uint8_t m) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & (uint8_t)~m)); }

/* $016306: jump in toward the nearest player ($00F234): face it (bit 0
 * of D1, which is $0F with no player), +$DE bit 0 and the tile priority
 * cleared, animation $32, state $1E with no speeds, and the jump's sound
 * (which keeps D3). Returns the D3.B $00F234 leaves (sor2_target_d3). */
static uint8_t jump_in(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    const uint16_t right = t.found ? (uint16_t)(t.dirs & 1u) : 1u;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | right));
    clear_bit8(self + OBJ_FLAGS_DE, 1u);
    clear_bit8(self + OBJ_TILES, 0x80u);
    set_anim(self, 0x32u);
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    sor2_w32(self + OBJ_SPEED_KEEP, 0u);
    sor2_w32(self + OBJ_RISE, 0u);
    sor2_sound_request(SOUND_JUMP);
    return sor2_target_d3(t);
}

/* $015AAC, $015AD8: start off screen above (height -$100, the drawn Y
 * a byte up, the tiles in front), animation 0, in `state`. */
static void enter_from_above(uint32_t self, uint16_t state) {
    sor2_w32(self + OBJ_HEIGHT, 0xFF000000u);
    sor2_w32(self + OBJ_POS + 4u, sor2_r32(self + OBJ_POS + 4u) + 0xFF000000u);
    set_bit8(self + OBJ_TILES, 0x80u);
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, 0u);
}

/*
 * @routine $015950
 *
 * Electra's state $14 (entering play), `self` (A2): the 32 bytes of move
 * odds and ranges for her level +$DF (6 at most) from ODDS_TABLE to +$E0.
 * Then by the low byte of +$CE (cleared): 1 waits for her section (bit 3
 * of +$DE set, bit 7 of +$49 cleared, state $16, animation 4); 2 drops in
 * (state $2A) and, on screen (camera X + shadow X not negative) with no
 * player within $40 across ($00F234; or none), sets bit 4 of +$DE, else
 * jumps in ($016306); 3 drops in (state $2C) and jumps in; any other
 * stands (bit 0 of +$DE cleared, state 2, animation 0). It returns the
 * D3.B it leaves: 2 and 3 that of the last $00F234 (sor2_target_d3), 1
 * and the rest `d3`.
 */
uint8_t sor2_electra_enter_d3(uint32_t self, uint8_t d3) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > 6u) level = 6u;
    const uint8_t *odds = sor2_data(ODDS_TABLE + ((uint32_t)level << 5), 32u);
    for (unsigned i = 0; i < 32u; i++) sor2_w8(self + OBJ_ODDS + i, odds[i]);
    const uint8_t how = (uint8_t)sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    switch (how) {
    case 1u:
        set_bit8(self + OBJ_FLAGS_DE, 0x08u);
        clear_bit8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_STATE, 0x16u);
        set_anim(self, 4u);
        return d3;
    case 2u: {
        enter_from_above(self, 0x2Au);
        if ((int16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X)) >= 0) {
            const sor2_target_t t = sor2_pick_target(self);
            if (!t.found || t.dx > 0x40u) {
                set_bit8(self + OBJ_FLAGS_DE, 0x10u);
                return sor2_target_d3(t);
            }
        }
        return jump_in(self);
    }
    case 3u:
        enter_from_above(self, 0x2Cu);
        return jump_in(self);
    default:
        clear_bit8(self + OBJ_FLAGS_DE, 1u);
        sor2_w16(self + OBJ_STATE, 2u);
        set_anim(self, 0u);
        return d3;
    }
}

/*
 * @routine $015E32
 *
 * Electra's state $16 (waiting), `self` (A2): while either spawn script's
 * record ($FFFCD6, $FFFCD2) is for the section $FFFC44 (its byte 1), or no
 * player is within $60 across ($00F234), nothing. Then she cracks her
 * whip: state $18, animation 6, +$CE and +$D0 cleared.
 */
void sor2_electra_wait(uint32_t self) {
    const uint8_t section = (uint8_t)sor2_r16(SECTION);
    if (*sor2_data(sor2_r32(SPAWN_OTHER) + 1u, 1u) == section) return;
    if (*sor2_data(sor2_r32(SPAWN_NEXT) + 1u, 1u) == section) return;
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found || t.dx > 0x60u) return;
    sor2_w16(self + OBJ_STATE, 0x18u);
    set_anim(self, 6u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
}

/*
 * @routine $015F60
 *
 * Place the spark `obj` (A0) at `self`'s (A2) shadow (+$20, +$24 longs),
 * its shadow Y a pixel up when bit 16 of `height` (D1) is set (and height
 * + $1_0000), and its drawn position there too. Facing left (bit 0 of
 * +$0F) `dx` (D0) is negated and `anim` (D2.W) + 1. Then the spark's X
 * speed +$5A = dx, height +$5E = height and animation +$0E = anim. Its caller $015F1A reads no register it
 * leaves.
 */
void sor2_spark_place(uint32_t obj, uint32_t self, uint32_t dx, uint32_t height, uint16_t anim) {
    sor2_w32(obj + OBJ_X, sor2_r32(self + OBJ_X));
    sor2_w32(obj + OBJ_Y, sor2_r32(self + OBJ_Y));
    if ((height & 0x00010000u) != 0u) {
        sor2_w16(obj + OBJ_Y, (uint16_t)(sor2_r16(obj + OBJ_Y) - 1u));
        height += 0x00010000u;
    }
    sor2_w32(obj + OBJ_POS, sor2_r32(obj + OBJ_X));
    sor2_w32(obj + OBJ_POS + 4u, sor2_r32(obj + OBJ_Y));
    if ((sor2_r8(self + OBJ_FACING) & 1u) != 0u) {
        dx = 0u - dx;
        anim = (uint16_t)(anim + 1u);
    }
    sor2_w32(obj + OBJ_SPARK_X, dx);
    sor2_w32(obj + OBJ_HEIGHT, height);
    sor2_w16(obj + OBJ_ANIM, anim);
}

/*
 * @routine $015F1A
 *
 * Throw a spark from `self` (A2) in a free item object ($010F6C): state
 * `state` (D3.W), +$2A = `keep` (D4), +$2E = `rise` (D5), placed by
 * $015F60 with `dx`, `height`, `anim` (D0, D1, D2.W), kind $10, `self`'s tile
 * base, +$10 = $FFFF, +$49 = 0, +$1E = $1C, +$48 = 0, no speeds. Returns
 * the slot (A0; with none free, not found and A0 = $FFFA00), which its
 * callers ($015EE0, $015F0C) write +$3A of either way.
 */
sor2_slot_t sor2_spark_throw(uint32_t self, uint32_t dx, uint32_t height, uint16_t anim, uint16_t state,
                             uint32_t keep, uint32_t rise) {
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) return s;
    const uint32_t obj = s.obj;
    sor2_w16(obj + OBJ_STATE, state);
    sor2_w32(obj + OBJ_SPEED_KEEP, keep);
    sor2_w32(obj + OBJ_RISE, rise);
    sor2_spark_place(obj, self, dx, height, anim);
    sor2_w16(obj + OBJ_KIND, SPARK_KIND);
    sor2_w16(obj + OBJ_TILES, sor2_r16(self + OBJ_TILES));
    sor2_w16(obj + OBJ_ANIM_ID, 0xFFFFu);
    sor2_w8(obj + OBJ_FLAGS_49, 0u);
    sor2_w8(obj + OBJ_FRAME_END, 0x1Cu);
    sor2_w8(obj + OBJ_FLAGS_48, 0u);
    sor2_w32(obj + OBJ_SPEED_X, 0u);
    sor2_w32(obj + OBJ_SPEED_Y, 0u);
    return s;
}

/*
 * @routine $015E72
 *
 * Electra's state $18 (the whip), `self` (A2). At the first tick (+$16 =
 * 1) of frame $0D a spark low along the ground (state $20, timer $1E),
 * of frame $0C one that leaps (state $22, timer 4) ($015F1A). At the
 * animation's end (bit 0 of +$1E) she fights: animation 0, state 2, bit
 * 0 of +$DE cleared, bit 7 of +$49 set; and the first enemy object
 * ($FFF100) steps on: state + 2, animation + 2 facing left, +$CE = 0.
 */
void sor2_electra_whip(uint32_t self) {
    if (sor2_r16(self + OBJ_TICK) == 1u) {
        if (sor2_r16(self + OBJ_FRAME) == 0x0Du) {
            const sor2_slot_t s = sor2_spark_throw(self, 0u, 0xFFCD0000u, 8u, 0x20u, 0u, 0xC000u);
            sor2_w16(s.obj + OBJ_TIMER, 0x1Eu);
        } else if (sor2_r16(self + OBJ_FRAME) == 0x0Cu) {
            const sor2_slot_t s =
                sor2_spark_throw(self, 0x000C0000u, 0xFFAC0000u, 0x0Au, 0x22u, 0x00020000u, 0x00010000u);
            sor2_w16(s.obj + OBJ_TIMER, 4u);
        }
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
    clear_bit8(self + OBJ_FLAGS_DE, 1u);
    set_bit8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w16(ENEMY_FIRST + OBJ_STATE, (uint16_t)(sor2_r16(ENEMY_FIRST + OBJ_STATE) + 2u));
    sor2_w16(ENEMY_FIRST + OBJ_ANIM, (uint16_t)(sor2_r16(ENEMY_FIRST + OBJ_ANIM) + 2u));
    set_bit8(ENEMY_FIRST + OBJ_FACING, 1u);
    sor2_w16(ENEMY_FIRST + OBJ_MOVE, 0u);
}

/* $015FD4 (the shared ending of $015FA6 and $015FEE): the spark goes out
 * of play. */
static void spark_out(uint32_t self) {
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_FRAME_END, 0u);
}

/* Flicker (bit 4 of +$1E) for the last ticks. */
static void flicker(uint32_t self) {
    sor2_w8(self + OBJ_FRAME_END, (uint8_t)(sor2_r8(self + OBJ_FRAME_END) ^ 0x10u));
}

/*
 * @routine $015FA6
 *
 * A spark in state $20 (thrown by $015E72), `self` (A2): X speed +$40 =
 * +$2A, the height +$5E moves by +$2E, which grows by $1800. The timer
 * +$3A counts down: below $14 it flickers; at 0 the spark is gone
 * ($015FD4).
 */
void sor2_spark_fly(uint32_t self) {
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_KEEP));
    const uint32_t rise = sor2_r32(self + OBJ_RISE);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + rise);
    sor2_w32(self + OBJ_RISE, rise + 0x1800u);
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER) - 1u);
    sor2_w16(self + OBJ_TIMER, timer);
    if (timer == 0u) {
        spark_out(self);
        return;
    }
    if (timer < 0x14u) flicker(self);
}

/*
 * @routine $015FEE
 *
 * A spark in state $22 (thrown by $015E72), `self` (A2). While it moves
 * (+$2A nonzero): X speed +$40 = +$2A, the height +$5E moves by +$2E,
 * which grows by $4000; on landing (height not negative) the height is 0,
 * the timer +$3A counts a bounce and the rise becomes -(rise >> 2); at
 * the last bounce it stops (+$2A = 0, timer $1E). Stopped, the timer
 * counts down with the spark flickering; at 0 the spark is gone
 * ($015FD4).
 */
void sor2_spark_bounce(uint32_t self) {
    if (sor2_r32(self + OBJ_SPEED_KEEP) == 0u) {
        const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER) - 1u);
        sor2_w16(self + OBJ_TIMER, timer);
        if (timer == 0u) {
            spark_out(self);
            return;
        }
        flicker(self);
        return;
    }
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_KEEP));
    const uint32_t rise = sor2_r32(self + OBJ_RISE);
    sor2_w32(self + OBJ_RISE, rise + 0x4000u);
    const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + rise;
    sor2_w32(self + OBJ_HEIGHT, height);
    if ((height & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER) - 1u);
    sor2_w16(self + OBJ_TIMER, timer);
    if (timer == 0u) {
        sor2_w32(self + OBJ_SPEED_KEEP, 0u);
        sor2_w16(self + OBJ_TIMER, 0x1Eu);
        return;
    }
    sor2_w32(self + OBJ_RISE, 0u - (uint32_t)((int32_t)sor2_r32(self + OBJ_RISE) >> 2));
}

/*
 * @routine $01603E
 *
 * Electra's state $1E (the jump, from $016306), `self` (A2): a hit or
 * hold reaction ($00541A, $00552C) when one is taken; else, while the
 * wait +$4A runs, it counts down. On frame 3's first tick (+$16 = 1) the
 * leap starts: height 0, X speed kept +$2A = -$2_0000 ($2_0000 facing left), rise
 * +$2E = -$6_0000. On frame 2 she flies: X speed +$40 = +$2A, the height
 * +$5E by +$2E, which grows by $5000; landing (height not negative) ends
 * it (height, speeds and rise 0, +$16 = 1). At the animation's end (bit
 * 0 of +$1E) she fights (animation 0, state 2); until then the jump hits
 * ($004FB2 with `d3`, the dispatcher's D3.B, which it passes down).
 */
void sor2_electra_jump(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_WAIT);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT, (uint8_t)(wait - 1u));
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 2u) {
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_KEEP));
        const uint32_t rise = sor2_r32(self + OBJ_RISE);
        sor2_w32(self + OBJ_RISE, rise + 0x5000u);
        const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + rise;
        sor2_w32(self + OBJ_HEIGHT, height);
        if ((height & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_KEEP, 0u);
            sor2_w32(self + OBJ_RISE, 0u);
            sor2_w16(self + OBJ_TICK, 1u);
        }
    } else if (sor2_r16(self + OBJ_TICK) == 1u && frame == 3u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        uint32_t keep = 0x00020000u;
        if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) keep = 0u - keep;
        sor2_w32(self + OBJ_SPEED_KEEP, keep);
        sor2_w32(self + OBJ_RISE, 0xFFFA0000u);
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        set_anim(self, 0u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    sor2_enemy_hit_test(self, d3);
}

/* The slot at $FFFA00 that the byte +$1F of `obj` names (sign-extended,
 * 32 bytes a slot). */
static uint32_t chain_slot(uint32_t obj) {
    return SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)(int8_t)sor2_r8(obj + OBJ_LINK) << 5);
}

/*
 * @inside $016204
 *
 * One link of the spark chain: the slot `slot` (A0) at X (`d0` + $49)
 * << 16 from self's X +$20 (negated when self faces right, +$0F bit 0
 * clear: the sparks go the way she faces),
 * the screen X word then + 4, and +$1E = $1C.
 */
static void spark_link(uint32_t self, uint32_t slot, uint16_t d0) {
    uint32_t x = (uint32_t)(uint16_t)(d0 + 0x49u) << 16;
    if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) x = 0u - x;
    sor2_w32(slot + OBJ_POS, x + sor2_r32(self + OBJ_X));
    sor2_w16(slot + OBJ_POS, (uint16_t)(sor2_r16(slot + OBJ_POS) + 4u));
    sor2_w8(slot + OBJ_FRAME_END, 0x1Cu);
}

/*
 * @inside $0161F4
 *
 * The next slot of the chain after `slot` (its +$1F) as a link at `d0`
 * ($016204, which it falls into); returns that slot (the original's A0).
 */
static uint32_t spark_next(uint32_t self, uint32_t slot, uint16_t d0) {
    const uint32_t next = chain_slot(slot);
    spark_link(self, next, d0);
    return next;
}

/*
 * @inside $0161A0
 *
 * The spark chain from `slot` (A0) stretched by `d1` (0-$63 between the
 * links' ends): the first link at d = $63 - d1, less 4; then eight links
 * at n * (d >> 3) for n = 1-8 (logical shift; the sums on words); the
 * last one's screen X word less 4. Returns the last slot (A0).
 */
static uint32_t spark_chain(uint32_t self, uint32_t slot, uint16_t d1) {
    const uint16_t d = (uint16_t)(0x63u - d1);
    spark_link(self, slot, (uint16_t)(d - 4u));
    const uint16_t step = (uint16_t)(d >> 3);
    uint16_t at = 0u;
    for (unsigned i = 0; i < 8u; i++) {
        at = (uint16_t)(at + step);
        slot = spark_next(self, slot, at);
    }
    sor2_w16(slot + OBJ_POS, (uint16_t)(sor2_r16(slot + OBJ_POS) - 4u));
    return slot;
}

/* The word at $01E626 + `index` (squares * $100) over $240 (the
 * original's DIVU; the quotient alone is read). */
static uint16_t spark_reach(uint16_t index) {
    return (uint16_t)(sor2_be16(sor2_data(SPARK_REACH + (uint32_t)(int32_t)(int16_t)index, 2u)) / 0x240u);
}

/*
 * @routine $0160E4
 *
 * Electra's state $20 (from her whip), `self` (A2), with the dispatcher's
 * D3.B `d3`: the hit and hold reactions first ($00541A, $00552C; taken:
 * nothing more). At the animation's end (bit 0 of +$1E) she fights
 * (animation 0, state 2). Else nothing more on frames above 7 (unsigned)
 * or on frame 1. Otherwise the whip hits ($004FB2, `d3`); with bit 1 of
 * +$49 (a hit held) the object she hit (+$86) gets animation $1A with its
 * facing bit. Then the count +$D0 goes up: up to $0F the spark chain from
 * her first slot (+$1F) reaches out (spark_chain by the reach at
 * ($0F - count) * 2), up to $1F it comes back (at (count - $10) * 2) and
 * the last slot's +$1E is cleared; past $1F her slot chain is freed
 * ($00570A), +$16 = 1 and the count 0. The dispatcher reads no register
 * it leaves.
 */
void sor2_electra_shock(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FRAME_END) & 0x01u) != 0u) {
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame > 7u || frame == 1u) return;
    sor2_enemy_hit_test(self, d3);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) set_anim(sor2_r32(self + OBJ_HIT), 0x1Au);
    const uint32_t slot = chain_slot(self);
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) + 1u);
    sor2_w16(self + OBJ_MOVE_D0, count);
    if (count <= 0x0Fu) {
        (void)spark_chain(self, slot, spark_reach((uint16_t)((uint16_t)(0x0Fu - count) << 1)));
    } else if (count <= 0x1Fu) {
        const uint32_t last = spark_chain(self, slot, spark_reach((uint16_t)((uint16_t)(count - 0x10u) << 1)));
        sor2_w8(last + OBJ_FRAME_END, 0u);
    } else {
        sor2_free_slot_chain(self);
        sor2_w16(self + OBJ_TICK, 1u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
    }
}
