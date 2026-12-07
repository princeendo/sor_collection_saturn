/*
 * Enemy kind $30 (table $01E674): the thrown state and the spray of
 * sparks it starts (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0 */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte */
    OBJ_X = 0x20u,         /* long, 16.16 */
    OBJ_Y = 0x24u,         /* long, 16.16 */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_HIT = 0x4Au,       /* byte: set by the hit test ($004B92) */
    OBJ_FRAMES = 0x52u,    /* byte: flight frames left */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_LINK_AA = 0xAAu,   /* long: the object whose Y follows */
    OBJ_B0 = 0xB0u,        /* word: the sparks' tile base */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    SPARKS = 0xFFFFFA60u,  /* 13 effect objects, $20 apart */
    SPARK_MOVES = 0xFFFFA900u, /* their motion records, $20 apart */
    SPARK_COUNT = 13u,
    SPARK_STRIDE = 0x20u,
};

/*
 * @routine $01F340
 *
 * Thrown: +$4A cleared and the thrown hit test ($004B92). When it hit
 * (+$4A set) or after its last flight frame (+$52 counted down to 0, a
 * byte) it is done: the height +$5E (long) and state cleared, +$49 and
 * +$1E = 0. Otherwise it moves: X +$20 less the X speed +$2A, Y +$24
 * plus the Y speed +$2E (longs). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind30_thrown_state(uint32_t self) {
    sor2_w8(self + OBJ_HIT, 0u);
    sor2_thrown_hit_test(self);
    if (sor2_r8(self + OBJ_HIT) == 0u) {
        sor2_w32(self + OBJ_X, sor2_r32(self + OBJ_X) - sor2_r32(self + OBJ_SPEED_X));
        sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + sor2_r32(self + OBJ_SPEED_Y));
        const uint8_t frames = (uint8_t)(sor2_r8(self + OBJ_FRAMES) - 1u);
        sor2_w8(self + OBJ_FRAMES, frames);
        if (frames != 0u) return;
    }
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_FLAGS_1E, 0u);
}

/*
 * @routine $01F544
 *
 * On frames with $FFFC11 & 3 = 0, a spark from the first free effect
 * object at $FFFA60 (state word +$00 negative; 13, $20 apart) and its
 * motion record at the same index from $FFA900: the object at +$AA takes
 * `self`'s Y +$24, and 1 more in its word; the spark gets +$0C = $30,
 * +$0A = `self`'s +$B0, +$1E = $1C, the animation $4A + (random & 7)
 * ($00F6B8), state 2; the record +$18 = $78, X speed +$08 = random * 4
 * and +$10 = random * 2 + $10000 (signed words), Y speed +$0C = `self`'s
 * +$2E + $FFFEC000, position +$00 and +$04 = `self`'s X and Y, height
 * +$14 = `self`'s +$5E + $FFBA0000; facing left (bit 0 of +$0F) its X
 * speed is negated. The spark's +$02 and +$06 are the record's X and Y,
 * +$06 plus its height. None free: nothing. Its caller ($01F3FC) reads
 * no register it leaves.
 */
void sor2_kind30_spark(uint32_t self) {
    if ((sor2_r8(FRAME_COUNT) & 0x03u) != 0u) return;
    uint32_t spark = SPARKS;
    uint32_t move = SPARK_MOVES;
    unsigned i = 0;
    while ((sor2_r16(spark) & 0x8000u) == 0u) {
        if (++i == SPARK_COUNT) return;
        spark += SPARK_STRIDE;
        move += SPARK_STRIDE;
    }
    const uint32_t linked = sor2_r32(self + OBJ_LINK_AA);
    sor2_w32(linked + OBJ_Y, sor2_r32(self + OBJ_Y));
    sor2_w16(linked + OBJ_Y, (uint16_t)(sor2_r16(linked + OBJ_Y) + 1u));
    sor2_w16(spark + 0x0Cu, 0x30u);
    sor2_w16(spark + 0x0Au, sor2_r16(self + OBJ_B0));
    sor2_w8(spark + 0x1Eu, 0x1Cu);
    sor2_w16(spark + 0x0Eu, (uint16_t)((sor2_random() & 7u) + 0x4Au));
    sor2_w16(spark + 0x00u, 2u);
    sor2_w16(move + 0x18u, 0x78u);
    sor2_w32(move + 0x08u, (uint32_t)(int32_t)(int16_t)sor2_random() << 2);
    sor2_w32(move + 0x10u, ((uint32_t)(int32_t)(int16_t)sor2_random() << 1) + 0x00010000u);
    sor2_w32(move + 0x0Cu, sor2_r32(self + OBJ_SPEED_Y) + 0xFFFEC000u);
    sor2_w32(move + 0x00u, sor2_r32(self + OBJ_X));
    sor2_w32(move + 0x04u, sor2_r32(self + OBJ_Y));
    sor2_w32(move + 0x14u, sor2_r32(self + OBJ_HEIGHT) + 0xFFBA0000u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) sor2_w32(move + 0x08u, 0u - sor2_r32(move + 0x08u));
    sor2_w32(spark + 0x02u, sor2_r32(move + 0x00u));
    sor2_w32(spark + 0x06u, sor2_r32(move + 0x04u) + sor2_r32(move + 0x14u));
}
