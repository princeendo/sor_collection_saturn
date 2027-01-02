/* Japan's own states of a player and what lies over one, and the slots of a new stage. Fields:
 * sor3_obj_b007.c. */
#include "sor3_b007.h"

SOR3_COLD_CODE

/* Japan's: per kind the address of its frames, and per kind a player's weight (1/256). */
SOR3_ADDR_ALL(k_jp_kinds, 0x002D1C);
SOR3_ADDR_ALL(k_jp_weights, 0x0111D8);

/* @routine JP $010BCA
 * An object that lies over the player whose +$C4 names it: at his place and in step with his
 * picture, with a frame for when he was hit ($04), one for four of his frames ($02), or none. */
void sor3_jp_overlay_10bca(uint32_t object) {
    const bool first = sor3_r32(0xFFDFC4) == (uint32_t)(int32_t)(int16_t)object;
    const uint32_t player = first ? 0xFFDF00u : 0xFFE000u;
    sor3_w16(object + 0x40u, (uint16_t)(sor3_r16(player + 0x40u) + sor3_r16(player + 0x38u)));
    sor3_w16(object + 0x44u, sor3_r16(player + 0x44u));

    const uint16_t state = sor3_r16(player);
    uint16_t frame = 0u;
    if (state >= 6u && state <= 0x0Au) {
        frame = 4u;
    } else {
        const uint16_t his = sor3_r16(player + 0x0Eu) & 0xFFFEu;
        if (his >= 0x98u && his <= 0x9Eu) frame = 2u;
    }
    sor3_w16(object + 0x10u, frame);

    const uint32_t kind = 2u * (sor3_r16(object + 0x0Cu) & 0xFFFEu);
    uint32_t steps = sor3_be32(sor3_data(k_jp_kinds + (uint32_t)(int16_t)(uint16_t)kind, 4u)) + frame;
    steps += (uint32_t)(int16_t)sor3_be16(sor3_data(steps, 2u));
    sor3_w32(object + 0x12u, steps);
    /* as many steps to come as the player's picture has */
    const uint16_t left = sor3_r16(player + 0x18u);
    const uint16_t at = (uint16_t)(2u + 8u * (uint32_t)(sor3_be16(sor3_data(steps, 2u)) - left));
    sor3_w16(object + 0x18u, left);
    sor3_w16(object + 0x1Au, at);
    sor3_w16(object + 0x1Cu, at);
    const uint8_t *const step = sor3_data(steps + (uint32_t)(int16_t)at, 8u);
    sor3_w16(object + 0x16u, sor3_be16(step));
    sor3_w8(object + 0x33u, step[6]);
    sor3_w8(object + 0x34u, step[7]);
    sor3_w16(object + 0x0Eu, frame | 1u);
}

/* @routine JP $010CEE
 * A player who slides to the left until his speed is used up. */
void sor3_jp_state_10cee(uint32_t object) {
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) & 0x7Fu);
    const uint16_t left = sor3_r16(object + 0x5Cu);
    if (left != 0u) sor3_w16(object + 0x5Cu, (uint16_t)(left - 1u));
    const uint32_t kind = (uint32_t)(int16_t)sor3_r16(object + 0x0Cu);
    const uint32_t gain = (uint32_t)sor3_be16(sor3_data(k_jp_weights + kind, 2u)) << 8;
    const uint32_t speed = sor3_r32(object + 0x38u) + gain;
    sor3_w32(object + 0x38u, speed);
    if ((speed & 0x80000000u) == 0u) {
        sor3_w32(object + 0x38u, 0u);
        sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
        sor3_w16(object, 0x44u);
    }
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 0x40u);
}

/* A frame of a fall: on by the speed +$8C, always to the left, and down. True: on the ground. */
static bool fall(uint32_t object) {
    const uint16_t aside = sor3_r16(object + 0x8Cu);
    const uint16_t left = (aside & 0x8000u) != 0u ? aside : (uint16_t)(0u - aside);
    sor3_w16(object + 0x50u, (uint16_t)(sor3_r16(object + 0x50u) + left));
    const uint32_t speed = sor3_r32(object + 0x4Cu);
    const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
    sor3_w32(object + 0x3Cu, height);
    sor3_w32(object + 0x4Cu, speed + 0x4000u);
    return ((speed + 0x4000u) & 0x80000000u) == 0u && (height & 0x80000000u) == 0u;
}

/* @routine JP $010E42
 * A player who was thrown: he falls, is hurt on the ground and springs up (+$6F bit 2), lies
 * (bit 3), and slides in again from the left. */
void sor3_jp_state_10e42(uint32_t object) {
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) | 0x80u);
    sor3_w32(object + 0x38u, 0u);
    const uint8_t wait = sor3_r8(object + 0x59u);
    if (wait != 0u) {
        sor3_w8(object + 0x59u, (uint8_t)(wait - 1u));
        return;
    }
    const uint8_t phase = sor3_r8(object + 0x6Fu);
    if ((phase & 4u) != 0u) {
        if ((sor3_r16(object + 0x3Cu) & 0x8000u) != 0u && !fall(object)) return;
        sor3_w32(object + 0x3Cu, 0u);
        if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
        sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 0x18u);
        sor3_w8(object + 0x6Fu, (phase & 0xFBu) | 8u);
        return;
    }
    if ((phase & 8u) != 0u) {
        if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
        sor3_w16(object, 0x14u);
        sor3_w32(object + 0x3Cu, 0u);
        sor3_w16(object + 0x38u, 0xFF80u);
        sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 0x40u);
        sor3_w8(object + 0x6Fu, phase & 0xF3u);
        sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) & 0x7Fu);
        sor3_w16(object + 0x5Cu, 480u);
        sor3_w16(object + 0x40u, (uint16_t)(sor3_r16(0xFFF710) + 0x30u));
        return;
    }
    if (!fall(object)) return;
    uint16_t harm = sor3_r16(object + 0x36u);
    if (sor3_r16_address(object + 0x60u) < 0xFFFFE100u) harm >>= 2; /* a player did it */
    const uint8_t force = sor3_r8(object + 0x6Cu);
    sor3_w8(object + 0x6Cu, (uint8_t)(force - harm));
    if (force <= (uint8_t)harm) {
        sor3_w8(object + 0x58u, 0u);
        sor3_w16(object, 6u);
    }
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 0x16u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 8u);
    sor3_w16(object + 0x62u, 0x1509u);
    sor3_w16(object + 0x8Cu, (uint16_t)((int16_t)sor3_r16(object + 0x8Cu) >> 1));
    sor3_w8(object + 0x6Fu, phase | 4u);
    sor3_w32(object + 0x54u, 0u);
    sor3_w32(object + 0x3Cu, 0xFFFFFFFFu);
    sor3_w32(object + 0x4Cu, 0xFFFE4000u);
}

/* @routine JP $01150A */
int32_t sor3_jp_depth_1150a(uint32_t object, uint32_t other) {
    return (int32_t)sor3_r16(other + 0x44u) - (int32_t)sor3_r16(object + 0x44u);
}

/* @routine $011650
 * Before a stage: the six slots for what players carry, all others' marks, and the free things. */
void sor3_slots_11650(void) {
    for (uint32_t slot = 0xFFE700u; slot < 0xFFEA00u; slot += 0x80u) {
        sor3_w16(slot + 0x0Cu, 0x4Eu);
        sor3_w16(slot + 0x0Au, 0x564u);
        sor3_w8(slot + 0x1Eu, 0u);
        sor3_w16(slot + 0x0Eu, 0u);
        sor3_w16(slot, 0u);
        sor3_w16(slot + 0x10u, 0xFFFFu);
        sor3_w8(slot + 0x6Fu, 0u);
        sor3_w8(slot + 0x58u, 0u);
        sor3_w8(slot + 0x5Bu, 0x80u);
        sor3_w16(slot + 0x6Au, 3u);
        sor3_w16(slot + 0x34u, 0x18u);
        sor3_w16(slot + 0x28u, 8u);
        sor3_w16(slot + 0x2Cu, 8u);
        sor3_w16(slot + 0x30u, 8u);
        sor3_w32(slot + 0x38u, 0u);
        sor3_w32(slot + 0x3Cu, 0u);
        sor3_w32(slot + 0x50u, 0u);
        sor3_w32(slot + 0x54u, 0u);
    }
    for (uint32_t slot = 0xFFDF00u; slot < 0xFFE700u; slot += 0x100u) {
        sor3_w8(slot + 0x5Bu, sor3_r8(slot + 0x5Bu) & 0xFEu);
    }
    for (uint32_t slot = 0xFFEB80u; slot < 0xFFF200u; slot += 0x80u) {
        sor3_w16(slot, 0u);
        sor3_w8(slot + 0x1Eu, 0u);
        sor3_w16(slot + 0x10u, 0xFFFFu);
    }
}
