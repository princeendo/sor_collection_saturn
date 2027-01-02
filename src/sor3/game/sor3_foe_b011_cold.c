/* Pieces of enemies' states that are seldom or never seen. The names of the fields are not
 * known yet: +$00 the state, +$0E the frame (bit 0: looks right), +$40 and +$44 the place,
 * +$48 a speed. */
#include "sor3_b011.h"

SOR3_COLD_CODE

enum { CAMERA_X = 0xFFF710 };

/* Go to a state, at its first frame. */
static void state(uint32_t object, uint16_t next, uint16_t frame) {
    sor3_w16(object, next);
    sor3_w16(object + 0x0Eu, (uint16_t)((sor3_r16(object + 0x0Eu) & 1u) | frame));
}

/* @routine $01BCD2 */
void sor3_foe_rise(uint32_t object) {
    sor3_w16(0xFFF806, 0u);
    sor3_w8(0xFFF804, 0u);
    state(object, 0x24u, 0x54u);
}

/* @routine $01BDB2
 * Nothing. */
void sor3_foe_1bdb2(uint32_t object) { (void)object; }

/* @routine $01BF14
 * How many whole steps of `step` go into `distance` >> `shift`, << `shift`. */
uint32_t sor3_foe_steps(int32_t distance, uint32_t shift, uint16_t step) {
    uint32_t steps = 0u;
    uint16_t left = (uint16_t)((uint32_t)(distance >> shift) - step);
    for (; (left & 0x8000u) == 0u; left = (uint16_t)(left - step)) steps++;
    return steps << shift;
}

/* $01C968: with the player at the edge of the screen, turn round and take his line. */
static void carry_edge(uint32_t object) {
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    const uint16_t x = sor3_r16(object + 0x40u);
    const uint16_t camera = sor3_r16(CAMERA_X);
    if ((sor3_r8(object + 0x0Fu) & 1u) != 0u) {
        if ((uint16_t)(camera + 0x158u) >= x) return;
    } else if ((uint16_t)(camera - 0x18u) < x) {
        return;
    }
    state(object, 0x2Au, 0x1Eu);
    sor3_w16(object + 0xCEu, 0x0Cu);
    sor3_w8(object + 0x0Fu, sor3_r8(object + 0x0Fu) ^ 1u);
    sor3_w32(object + 0x44u, sor3_r32(sor3_r32(object + 0xD8u) + 0x44u));
    sor3_w16(object + 0xD4u, 0x3Cu);
    sor3_w16(object + 0xD0u, 0x14u);
    const uint16_t more = (uint16_t)(sor3_r16(object + 0xD6u) + 0x20u);
    sor3_w16(object + 0xD6u, more < 0x180u ? more : 0x180u);
}

/* $01C906: wait, then turn round; until then go on while on the screen. */
static void carry_wait(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if ((left & 0x8000u) == 0u) {
        const int16_t x = (int16_t)sor3_r16(object + 0x40u);
        const uint16_t camera = sor3_r16(CAMERA_X);
        if ((int16_t)(uint16_t)(camera - 0x28u) > x || (int16_t)(uint16_t)(camera + 0x160u) < x) return;
        sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
        return;
    }
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object + 0xCEu, (uint16_t)(sor3_r16(object + 0xCEu) + 2u));
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) | 0x80u);
    sor3_w8(object + 0xDEu, sor3_r8(object + 0xDEu) | 1u);
    sor3_w32(object + 0x48u, 0u - sor3_r32(object + 0x48u));
    sor3_w32(object + 0x4Cu, 0x01200000u - sor3_r32(object + 0x44u));
    sor3_w16(object + 0x44u, 0x0120u);
    sor3_w8(object + 0x0Fu, sor3_r8(object + 0x0Fu) ^ 1u);
}

/* @routine $01C8F6
 * The step +$CE of the state $24 (the jump table at $01C902). */
void sor3_foe_carry(uint32_t object) {
    switch (sor3_index(0x01C8FEu, sor3_r16(object + 0xCEu), 2u, 2u)) {
    case 0u: carry_wait(object); break;
    default: carry_edge(object); break;
    }
}

/* @routine $01CB0C
 * Wait, then let go. */
void sor3_foe_carried(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD4u) - 1u);
    sor3_w16(object + 0xD4u, left);
    if ((left & 0x8000u) == 0u) return;
    sor3_w16(object + 0xD4u, 0u);
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) & 0x7Fu);
    sor3_w32(object + 0x44u, sor3_r32(sor3_r32(object + 0xD8u) + 0x44u));
    sor3_w8(object + 0xC8u, sor3_r8(object + 0xC8u) | 1u);
    sor3_w8(object + 0xDEu, sor3_r8(object + 0xDEu) & 0xFEu);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    state(object, 0x28u, 0x22u);
}

/* @routine $01D910
 * Nothing. */
void sor3_foe_1d910(uint32_t object) { (void)object; }
