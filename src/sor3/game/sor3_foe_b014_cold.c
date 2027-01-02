/* Batch 14's seldom-run pieces. But for two they are Japan's alone: an enemy that rides on or
 * carries another part. +$58 and +$CB are flags, +$CE a step, +$6C an energy. */
#include "sor3_b014.h"

SOR3_COLD_CODE

enum { CAMERA_X = 0xFFF710, CAMERA_SPEED = 0xFF88DC };

/* The frame, the way it looks kept. */
static void frame(uint32_t object, uint16_t number) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | number);
}

/* @routine $025708 */
void sor3_state2_25708(uint32_t object) { sor3_w16(object, 2u); }

/* @routine JP $028290
 * Fall until the ground is reached. */
void sor3_jp_land_28290(uint32_t object) {
    const uint32_t speed = sor3_r32(object + 0x4Cu);
    const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
    sor3_w32(object + 0x3Cu, height);
    sor3_w32(object + 0x4Cu, speed + 0x4000u);
    if ((int32_t)(speed + 0x4000u) < 0 || (int32_t)height < 0) return;
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    sor3_w32(object + 0x54u, 0u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w32(object + 0x38u, 0u);
    frame(object, 0u);
    sor3_w16(object, 2u);
}

/* @routine $0276E6 */
void sor3_state2_276e6(uint32_t object) {
    sor3_w16(object, 2u);
    frame(object, 2u);
}

/* @routine JP $02843E
 * Put an object left of the picture. */
void sor3_jp_enter_left(uint32_t object) {
    sor3_w32(object + 0x40u, (uint32_t)(uint16_t)(sor3_r16(CAMERA_X) - 0x28u) << 16);
}

/* @routine JP $028450
 * Put an object right of the picture. */
void sor3_jp_enter_right(uint32_t object) {
    sor3_w32(object + 0x40u, (uint32_t)(uint16_t)(sor3_r16(CAMERA_X) + 0x168u) << 16);
}

SOR3_ADDR_ALL(k_enter_speeds, 0x02864C);

/* @routine JP $028642
 * The speed with which it comes in. `entry` is a byte offset. */
void sor3_jp_enter_speed(uint32_t object, uint16_t entry) {
    const uint32_t at = k_enter_speeds + (uint32_t)(int32_t)(int16_t)entry;
    sor3_w32(object + 0x48u, sor3_be32(sor3_data(at, 4u)));
}

/* @routine JP $028CF0
 * Up for 128 frames, down for 128. */
void sor3_jp_sway(uint32_t object) {
    const uint16_t n = (uint16_t)(sor3_r16(object + 0x68u) + 1u);
    sor3_w16(object + 0x68u, n);
    sor3_w32(object + 0x4Cu, (n & 0x80u) != 0u ? 1u << 15 : 0u - (1u << 15));
}

/* @routine JP $028D5E
 * Keep an object between $F0 and $F8 in the picture, at the picture's speed and half a dot.
 * True: it was not there. */
bool sor3_jp_edge_speed(uint32_t object) {
    const int16_t x = (int16_t)(uint16_t)(sor3_r16(object + 0x40u) - sor3_r16(CAMERA_X));
    if (x > 0xF8) {
        sor3_w32(object + 0x50u, sor3_r32(CAMERA_SPEED) - (1u << 15));
        return true;
    }
    if (x < 0xF0) {
        sor3_w32(object + 0x50u, sor3_r32(CAMERA_SPEED) + (1u << 15));
        return true;
    }
    return false;
}

/* @routine JP $029188
 * Hang an object $38 above and $14 behind its other part (+$70), and let it look the same way. */
void sor3_jp_part_drop(uint32_t object) {
    const uint32_t part = sor3_r16_address(object + 0x70u);
    const uint32_t right = sor3_r8(part + 0x0Fu) & 1u;
    sor3_w16(object + 0x3Cu, (uint16_t)-0x38);
    sor3_w16(object + 0x0Eu, (uint16_t)((sor3_r16(object + 0x0Eu) & 0xFFFEu) | right));
    sor3_w16(object + 0x38u, (uint16_t)(right != 0u ? -0x14 : 0x14));
}

/* @routine JP $0291C8
 * A hit (+$58 bit 2, +$36 how hard) on such an enemy: lose energy, a life (+$8A) when none is left, fall
 * or die. Returns the callers to leave. */
unsigned sor3_jp_part_hit(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0x58u);
    if ((flags & 4u) == 0u) return 0u;
    const uint8_t spared = sor3_r8(object + 0x6Fu) & 1u;
    sor3_w8(object + 0x6Fu, spared);
    sor3_w8(object + 0x58u, flags & 0xDBu);
    sor3_w16(object + 0x10u, 0xFFFFu);
    const uint16_t hit = sor3_r16(object + 0x36u);
    const uint16_t right = (uint16_t)((flags & 1u) ^ (hit >> 14 & 1u));
    if (spared != 0u) return 1u;

    const int8_t energy = (int8_t)sor3_r8(object + 0x6Cu);
    const int left = energy - (int)(hit & 0x3Fu);
    sor3_w8(object + 0x6Cu, (uint8_t)left);
    const uint16_t lives = sor3_r16(object + 0x8Au);
    if (left <= 0 && lives == 0u) {
        sor3_w8(object + 0x58u, 0u);
        sor3_w16(object + 0x8Cu, 3u);
        sor3_w16(object + 0x0Eu, right | 0x14u);
        sor3_w16(object, 6u);
        sor3_w16(object + 0x36u, 0u);
        return 1u;
    }
    if (left <= 0) {
        sor3_w16(object + 0x8Au, (uint16_t)(lives - 1u));
        sor3_w8(object + 0x6Cu, (uint8_t)(left + 0x34));
        sor3_w8(object + 0x6Du, 0x34u);
    }
    frame(object, 0x12u);
    sor3_w16(object, 0x20u);
    sor3_w16(object + 0x5Cu, 0x1Eu);
    sor3_w16(object + 0x36u, 0u);
    return 1u;
}

/* Two speeds an entry: across (+$C0) and into the picture (+$C4). */
SOR3_ADDR_ALL(k_recoils, 0x0292F4);

/* One step of $4000 towards 0. True: it is 0 now. */
static bool slow_down(uint32_t at, int32_t speed) {
    const uint32_t next = speed < 0 ? (uint32_t)speed + 0x4000u : (uint32_t)speed - 0x4000u;
    sor3_w32(at, next);
    return next == 0u;
}

/* @routine JP $02929A
 * The push that one who holds the object (+$60) gives it in five of his frames: take it, then add
 * it to the speed until it is used up. */
void sor3_jp_recoil(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0xCBu);
    if ((flags & 0x80u) == 0u) {
        if ((sor3_r8(object + 0x58u) & 6u) == 0u) return;
        const uint32_t n = (sor3_r16(sor3_r16_address(object + 0x60u) + 0x0Eu) & 0x1FEu) - 0x3Eu;
        if (n >= 0x0Au) return;
        const uint8_t *const push = sor3_data(k_recoils + 4u * (n == 8u ? 4u : n), 8u);
        sor3_w32(object + 0xC0u, sor3_be32(push));
        sor3_w32(object + 0xC4u, sor3_be32(push + 4));
        sor3_w8(object + 0xCBu, flags | 0x80u);
        return;
    }
    const int32_t across = (int32_t)sor3_r32(object + 0xC0u);
    const int32_t into = (int32_t)sor3_r32(object + 0xC4u);
    if (across != 0 ? slow_down(object + 0xC0u, across) : into != 0 && slow_down(object + 0xC4u, into)) {
        sor3_w8(object + 0xCBu, flags & 0x7Fu);
        sor3_w32(object + 0xC0u, 0u);
        sor3_w32(object + 0xC4u, 0u);
    }
    sor3_w32(object + 0x50u, sor3_r32(object + 0x50u) + sor3_r32(object + 0xC0u));
    sor3_w32(object + 0x54u, sor3_r32(object + 0x54u) + sor3_r32(object + 0xC4u));
}
