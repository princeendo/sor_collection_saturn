/*
 * Kind $30 enemies (state table $01E674, Stage 8): the objects they
 * throw and the sparks they scatter (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_SCREEN_X = 0x02u, /* long */
    OBJ_SCREEN_Y = 0x06u, /* long */
    OBJ_0A = 0x0Au,       /* word */
    OBJ_KIND = 0x0Cu,     /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left (the low byte is +$0F) */
    OBJ_ANIM_LO = 0x0Fu,  /* byte */
    OBJ_1E = 0x1Eu,       /* byte */
    OBJ_X = 0x20u,        /* long: the shadow X */
    OBJ_Y = 0x24u,        /* long: the shadow Y */
    OBJ_28 = 0x28u,       /* word */
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_OWNER = 0x34u,    /* long: the thrower */
    OBJ_52 = 0x52u,       /* byte */
    OBJ_OFFSET_X = 0x5Au, /* long */
    OBJ_OFFSET_Y = 0x5Eu, /* long */
    OBJ_66 = 0x66u,       /* words +$66, +$68, +$6A */
    OBJ_PARTNER = 0xAAu,  /* long: the object a spark's partner follows */
    OBJ_B0 = 0xB0u,       /* word */
    OBJ_COUNT = 0xD0u,    /* word: frames, a spark every 8 */
    SPARK_FIRST = 0xFFFFFA60u, /* 13 effect objects of $20 bytes */
    SPARK_MOTION = 0xFFFFA900u, /* each one's motion, $20 bytes apart */
    SPARK_COUNT = 13u,
    SPARK_STRIDE = 0x20u,
    /* a spark's motion record */
    MOT_X = 0x00u,  /* long */
    MOT_Y = 0x04u,  /* long */
    MOT_SPEED_X = 0x08u, /* long */
    MOT_0C = 0x0Cu, /* long */
    MOT_10 = 0x10u, /* long */
    MOT_HEIGHT = 0x14u, /* long */
    MOT_18 = 0x18u, /* word */
};

/*
 * @routine $01F160
 *
 * Set up the object `obj` (A0, a free item slot) that kind $30 `self`
 * (A2) throws: +$34 = self, kind $30, +$0A = self's +$B0, +$1E = $1C;
 * placed at self's shadow ($010FC8) offset by `dx` (D0) and `dy` (D1) +
 * self's height +$5E, facing as self; animation `anim` (D5.W) with
 * self's facing ($011004); state $2C; +$66, +$68 and +$6A = 4; +$28 =
 * $10; animation bit 0 cleared, and when self faces left +$2A is negated
 * and bit 0 set; the X offset +$5A is moved into +$20 and +$02; +$52 =
 * $28. Its caller ($01F14C) reads no register it leaves.
 */
void sor2_kind30_throw_setup(uint32_t obj, uint32_t self, uint32_t dx, uint32_t dy, uint16_t anim) {
    sor2_w32(obj + OBJ_OWNER, self);
    sor2_w16(obj + OBJ_KIND, 0x30u);
    sor2_w16(obj + OBJ_0A, sor2_r16(self + OBJ_B0));
    sor2_w8(obj + OBJ_1E, 0x1Cu);
    sor2_place_at_shadow(obj, self, dx, dy + sor2_r32(self + OBJ_OFFSET_Y));
    (void)sor2_anim_with_facing(obj, self, anim);
    sor2_w16(obj + OBJ_STATE, 0x2Cu);
    sor2_w16(obj + OBJ_66, 4u);
    sor2_w16(obj + OBJ_66 + 2u, 4u);
    sor2_w16(obj + OBJ_66 + 4u, 4u);
    sor2_w16(obj + OBJ_28, 0x10u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 0xFFFEu));
    if ((sor2_r8(self + OBJ_ANIM_LO) & 1u) != 0u) {
        sor2_w32(obj + OBJ_SPEED_2A, 0u - sor2_r32(obj + OBJ_SPEED_2A));
        sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) | 1u));
    }
    const uint32_t off = sor2_r32(obj + OBJ_OFFSET_X);
    sor2_w32(obj + OBJ_OFFSET_X, 0u);
    sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + off);
    sor2_w32(obj + OBJ_SCREEN_X, sor2_r32(obj + OBJ_SCREEN_X) + off);
    sor2_w8(obj + OBJ_52, 0x28u);
}

/*
 * @routine $01F1D4
 *
 * Every eighth frame (+$D0 & 7 = 0) kind $30 `self` (A2) scatters a
 * spark into the first free effect object of the 13 at $FFFA60 (state
 * word negative), with its motion record at $FFA900 + the same offset;
 * none free, nothing. The object +$AA takes self's shadow Y, plus `dy`
 * (D5.W) in its whole part. The spark: kind $30, +$0A = self's +$B0,
 * +$1E = $1C, animation $4A + random & 7, state 1; the record: +$18 =
 * $36, X speed (random & $3FFF) + `speed_x` (D4), +$0C = (random & $1FFF)
 * + $FFFEC000, +$10 = -(random & $1FFF), position self's shadow X - $10
 * (+ $10 and the speed negated when self faces left) and Y, height
 * $FFC00000; the spark's screen position follows (Y + height). Four
 * random words ($00F6B8), in that order. Its callers ($01EF9C, $01EFF2,
 * $01F064) read no register it leaves.
 */
void sor2_kind30_spark_from(uint32_t self, uint32_t speed_x, uint16_t dy) {
    if ((sor2_r16(self + OBJ_COUNT) & 7u) != 0u) return;
    uint32_t spark = SPARK_FIRST;
    uint32_t mot = SPARK_MOTION;
    unsigned i = 0;
    for (; i < SPARK_COUNT; i++, spark += SPARK_STRIDE, mot += SPARK_STRIDE) {
        if ((sor2_r16(spark + OBJ_STATE) & 0x8000u) != 0u) break;
    }
    if (i == SPARK_COUNT) return;
    const uint32_t partner = sor2_r32(self + OBJ_PARTNER);
    sor2_w32(partner + OBJ_Y, sor2_r32(self + OBJ_Y));
    sor2_w16(partner + OBJ_Y, (uint16_t)(sor2_r16(partner + OBJ_Y) + dy));
    sor2_w16(spark + OBJ_KIND, 0x30u);
    sor2_w16(spark + OBJ_0A, sor2_r16(self + OBJ_B0));
    sor2_w8(spark + OBJ_1E, 0x1Cu);
    sor2_w16(spark + OBJ_ANIM, (uint16_t)((sor2_random() & 7u) + 0x4Au));
    sor2_w16(spark + OBJ_STATE, 1u);
    sor2_w16(mot + MOT_18, 0x36u);
    sor2_w32(mot + MOT_SPEED_X, (uint32_t)(sor2_random() & 0x3FFFu) + speed_x);
    sor2_w32(mot + MOT_0C, (uint32_t)(sor2_random() & 0x1FFFu) + 0xFFFEC000u);
    sor2_w32(mot + MOT_10, 0u - (uint32_t)(sor2_random() & 0x1FFFu));
    sor2_w32(mot + MOT_X, sor2_r32(self + OBJ_X));
    sor2_w32(mot + MOT_Y, sor2_r32(self + OBJ_Y));
    sor2_w32(mot + MOT_HEIGHT, 0xFFC00000u);
    uint32_t shift = 0xFFF00000u;
    if ((sor2_r8(self + OBJ_ANIM_LO) & 1u) != 0u) {
        sor2_w32(mot + MOT_SPEED_X, 0u - sor2_r32(mot + MOT_SPEED_X));
        shift = 0x00100000u;
    }
    sor2_w32(mot + MOT_X, sor2_r32(mot + MOT_X) + shift);
    sor2_w32(spark + OBJ_SCREEN_X, sor2_r32(mot + MOT_X));
    sor2_w32(spark + OBJ_SCREEN_Y, sor2_r32(mot + MOT_Y) + sor2_r32(mot + MOT_HEIGHT));
}
