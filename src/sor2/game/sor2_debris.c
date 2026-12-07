/*
 * Debris pieces (M2.2c, Stage 8): records of $20 bytes at $FFA900, each
 * shown by an effect slot at $FFFA60.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    REC_X = 0x00u,      /* long, 16.16 */
    REC_Y = 0x04u,      /* long */
    REC_SPEED_X = 0x08u, /* long */
    REC_SPEED_Z = 0x0Cu, /* long */
    REC_SPEED_Y = 0x10u, /* long */
    REC_Z = 0x14u,      /* long: the height, negative above the ground */
    REC_LIFE = 0x18u,   /* word: frames left */
    SLOT_STATE = 0x00u, /* word */
    SLOT_X = 0x02u,     /* long */
    SLOT_Y = 0x06u,     /* long */
    SLOT_VISIBLE = 0x1Eu, /* byte; bit 4: drawn */
    FRAME_COUNT = 0xFFFFFC11u, /* byte: bit 0 alternates each frame */
};

/* $01F2CA, the shared body of $01F2BA and $01F2C4 with the gravity
 * `gravity` (their D4). */
static void debris_step(uint32_t rec, uint32_t slot, uint32_t gravity) {
    const uint16_t life = (uint16_t)(sor2_r16(rec + REC_LIFE) - 1u);
    sor2_w16(rec + REC_LIFE, life);
    if (life == 0u) {
        sor2_w16(slot + SLOT_STATE, 0xFFFFu);
        sor2_w8(slot + SLOT_VISIBLE, 0u);
        return;
    }
    if (life <= 0x14u && (sor2_r8(FRAME_COUNT) & 0x01u) == 0u) {
        sor2_w8(slot + SLOT_VISIBLE, (uint8_t)(sor2_r8(slot + SLOT_VISIBLE) ^ 0x10u));
    }
    sor2_w32(rec + REC_X, sor2_r32(rec + REC_X) + sor2_r32(rec + REC_SPEED_X));
    sor2_w32(rec + REC_Y, sor2_r32(rec + REC_Y) + sor2_r32(rec + REC_SPEED_Y));
    const uint32_t vz = sor2_r32(rec + REC_SPEED_Z);
    sor2_w32(rec + REC_SPEED_Z, vz + gravity);
    const uint32_t z = sor2_r32(rec + REC_Z) + vz;
    sor2_w32(rec + REC_Z, z);
    if ((z & 0x80000000u) == 0u) {
        sor2_w32(rec + REC_Z, 0u);
        sor2_w32(rec + REC_SPEED_Z, 0u - (uint32_t)((int32_t)vz >> 2));
        sor2_w32(rec + REC_SPEED_X, (uint32_t)((int32_t)sor2_r32(rec + REC_SPEED_X) >> 1));
    }
    sor2_w32(slot + SLOT_X, sor2_r32(rec + REC_X));
    sor2_w32(slot + SLOT_Y, sor2_r32(rec + REC_Y));
    sor2_w32(slot + SLOT_Y, sor2_r32(slot + SLOT_Y) + sor2_r32(rec + REC_Z));
}

/*
 * @routine $01F2BA
 *
 * Move the debris record `rec` (A2) with gravity $2000 and show it in
 * the slot `slot` (A1): its life +$18 counts down (at 0 the slot's state
 * becomes $FFFF and its +$1E 0, and nothing more); at $14 or less it
 * blinks (+$1E bit 4 toggled) on frames with $FFFC11 bit 0 clear. X +$00
 * and Y +$04 gain their speeds +$08 and +$10; the height +$14 gains the
 * Z speed +$0C, which gains the gravity. Landed (the height not
 * negative): height 0, the Z speed -(old Z speed >> 2) and the X speed
 * halved (arithmetic shifts). The slot's X +$02 = X, Y +$06 = Y +
 * height. Its caller ($01F0E8, in the loop at $01F0BE) reads no register
 * it leaves (D1, its loop count, is not touched).
 */
void sor2_debris_step_light(uint32_t rec, uint32_t slot) { debris_step(rec, slot, 0x00002000u); }

/*
 * @routine $01F2C4
 *
 * As $01F2BA, with gravity $5000. Its caller ($01F0DA) reads no register
 * it leaves.
 */
void sor2_debris_step_heavy(uint32_t rec, uint32_t slot) { debris_step(rec, slot, 0x00005000u); }
