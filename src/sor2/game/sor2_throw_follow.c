/*
 * An object being thrown (M2.2b): it follows the thrower's throw from
 * tables of offsets, then flies off. State handlers that the per-kind
 * state tables dispatch to ($00B47A, $00B516).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,       /* word: $0A flying (thrown) */
    OBJ_KIND = 0x0Cu,        /* word: the kind, an even table index */
    OBJ_ANIM = 0x0Eu,        /* word; bit 0: the facing */
    OBJ_FRAME_TIMER = 0x16u, /* word: 1 on a frame's last tick */
    OBJ_FRAME = 0x18u,       /* word: the animation frame */
    OBJ_SPEED_Y = 0x2Eu,     /* long: the height's speed */
    OBJ_X = 0x40u,           /* word */
    OBJ_FLAGS_48 = 0x48u,    /* bit 6: flies upward (a nonzero speed) */
    OBJ_FLAGS_49 = 0x49u,    /* bit 7: in play */
    OBJ_THROW_X = 0x5Au,     /* word: the X offset in the throw */
    OBJ_HEIGHT = 0x5Eu,      /* word: the height */
    OBJ_DAMAGE = 0x8Eu,      /* word */
    OBJ_HELD_BY = 0x8Au,     /* long: the thrower */
    OBJ_92 = 0x92u,          /* word */
    ANIM_THROW_2A = 0x2Au,   /* animations with their own offset tables */
    ANIM_THROW_2C = 0x2Cu,
    OFFSETS_2A = 0x00D1D6u,  /* a word offset to the frames, then the frame count */
    OFFSETS_2C = 0x00D1DAu,
    OFFSETS_BY_KIND = 0x00D1DEu, /* per thrower kind: as above */
    FLIGHT_2C = 0x00D550u,   /* per thrower kind, 8 bytes: speed (long), +$92, +$8E */
    FLIGHT = 0x00D558u,
    FLIGHT_BY_KIND = 0x00D460u,
    OFFSETS_FLIP = 0x00D3E8u, /* $00D356's offsets per thrower kind */
};

static int32_t sext16(uint16_t v) { return (int16_t)v; }
static uint16_t rd16(uint32_t addr) { return sor2_be16(sor2_data(addr, 2u)); }

/*
 * The throw's offsets at `table` (a word offset to the frames, then the
 * last step) for step `step` (the original's D0.W: 8 * frame + 2 *
 * facing): +$5A from the frame's first word and +$5E from its third.
 * Returns the last step (D2.W).
 */
static uint16_t follow(uint32_t self, uint32_t table, uint16_t step) {
    const uint16_t last = rd16(table + 2u);
    const uint32_t frames = (uint32_t)((int32_t)table + sext16(rd16(table)));
    const uint32_t at = (uint32_t)((int32_t)frames + sext16(step));
    sor2_w16(self + OBJ_THROW_X, rd16(at));
    sor2_w16(self + OBJ_HEIGHT, rd16(at + 4u));
    return last;
}

/* The throw's step (D1.W): 8 * the frame, one frame back on its last tick. */
static uint16_t throw_step(uint32_t self) {
    uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (sor2_r16(self + OBJ_FRAME_TIMER) == 1u) frame = (uint16_t)(frame - 1u);
    return (uint16_t)(frame << 3);
}

/*
 * The end of a throw ($00D3A8, shared by $00D132 and $00D356): X takes
 * the throw's X offset, which clears; the object flies (state $0A, +$48
 * keeps only bit 7, +$49 bit 7 clear) with the speed, +$92 and +$8E at
 * `flight` + 4 * the thrower's kind (bit 6 of +$48 when the speed is
 * nonzero).
 */
static void release(uint32_t self, uint32_t thrower, uint32_t flight) {
    sor2_w16(self + OBJ_X, sor2_r16(self + OBJ_THROW_X));
    sor2_w16(self + OBJ_THROW_X, 0u);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & 0x80u));
    sor2_w16(self + OBJ_STATE, 0x0Au);
    const uint32_t at = (uint32_t)((int32_t)flight + sext16((uint16_t)(rd16(thrower + OBJ_KIND) * 4u)));
    const uint32_t speed = sor2_be32(sor2_data(at, 4u));
    sor2_w32(self + OBJ_SPEED_Y, speed);
    if (speed != 0u) sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) | 0x40u));
    sor2_w16(self + OBJ_92, rd16(at + 4u));
    sor2_w16(self + OBJ_DAMAGE, rd16(at + 6u));
}

/*
 * @routine $00D132
 *
 * One frame of `self` (A2) being thrown by its holder +$8A: the thrown
 * object's hit test ($00513A), +$49 bit 7 cleared, then the offsets for
 * this frame from the table for self's animation $2A or $2C (with flight
 * table $00D558 or $00D550; $2C adds the thrower's height), else for the
 * thrower's kind (flight table $00D460). On the table's last step it is
 * released ($00D3A8). Its callers ($00B47A, $00B516) read no register it
 * leaves.
 */
void sor2_follow_throw_by_anim(uint32_t self) {
    sor2_thrown_hit(self);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    const uint16_t step = throw_step(self);
    const uint16_t at = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) * 2u + step);
    const uint32_t thrower = sor2_r32(self + OBJ_HELD_BY);
    const uint16_t anim = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0xFFFEu);
    uint32_t flight;
    uint16_t last;
    if (anim == ANIM_THROW_2A) {
        flight = FLIGHT;
        last = follow(self, OFFSETS_2A, at);
    } else if (anim == ANIM_THROW_2C) {
        flight = FLIGHT_2C;
        last = follow(self, OFFSETS_2C, at);
        sor2_w16(self + OBJ_HEIGHT, (uint16_t)(sor2_r16(self + OBJ_HEIGHT) + rd16(thrower + OBJ_HEIGHT)));
    } else {
        flight = FLIGHT_BY_KIND;
        const uint16_t k = (uint16_t)(rd16(thrower + OBJ_KIND) * 2u);
        last = follow(self, (uint32_t)((int32_t)OFFSETS_BY_KIND + sext16(k)), at);
    }
    if (step == last) release(self, thrower, flight);
}

/*
 * @routine $00D356
 *
 * The same with one table per thrower kind at $00D3E8 and the flight
 * table $00D558. Its callers ($00B47A, $00B516) read no register it
 * leaves.
 */
void sor2_follow_throw(uint32_t self) {
    sor2_thrown_hit(self);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    const uint16_t step = throw_step(self);
    const uint16_t at = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) * 2u + step);
    const uint32_t thrower = sor2_r32(self + OBJ_HELD_BY);
    const uint16_t k = (uint16_t)(rd16(thrower + OBJ_KIND) * 2u);
    const uint16_t last = follow(self, (uint32_t)((int32_t)OFFSETS_FLIP + sext16(k)), at);
    if (step == last) release(self, thrower, FLIGHT);
}
