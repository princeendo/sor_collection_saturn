/* Pieces of the stages. An object's +$0A is its first tile, +$0C its kind, +$1E flags ($10: shown). */
#include <string.h>

#include "sor3_b018.h"

/* A timer that counts up to `frames`. True: it began anew. */
static bool tick(uint32_t timer, uint8_t frames) {
    const uint8_t time = sor3_r8(timer);
    sor3_w8(timer, (uint8_t)(time + 1u) == frames ? 0u : (uint8_t)(time + 1u));
    return time == 0u;
}

/* The next of `steps` colours, in turn. The palette is to be sent. */
static uint32_t next_step(uint32_t step, uint8_t steps) {
    uint8_t n = (uint8_t)(sor3_r8(step) + 1u);
    if (n == steps) n = 0u;
    sor3_w8(step, n);
    sor3_w8(0xFFF500, 1u);
    return n;
}

static void colours(uint32_t to, const uint8_t *from, uint32_t n) {
    for (uint32_t i = 0u; i < 2u * n; i += 2u) sor3_w16(to + i, sor3_be16(from + i));
}

SOR3_ADDR(k_colours_36640, 0x036690, 0x037976, 0x036690);
SOR3_ADDR(k_colours_3669e, 0x036700, 0x0379E6, 0x036700);
SOR3_ADDR(k_colours_3676c, 0x0367DC, 0x037AC2, 0x0367DC);
SOR3_ADDR(k_colours_368e6, 0x036948, 0x037C2E, 0x036948);
SOR3_ADDR(k_colours_36958, 0x0369D4, 0x037CBA, 0x0369D4);
SOR3_ADDR(k_colours_38146, 0x038196, 0x03947C, 0x038196);
SOR3_ADDR(k_colours_381a2, 0x0381F2, 0x0394D8, 0x0381F2);

/* @routine $036640 */
void sor3_colours_36640(void) {
    if (!tick(0xFF8804, 5u)) return;
    colours(0xFFFA42, sor3_data(SOR3_ED(k_colours_36640) + 2u * next_step(0xFF8805, 7u), 2u), 1u);
}

/* @routine $03669E */
void sor3_colours_3669e(void) {
    if (!tick(0xFF8806, 6u)) return;
    const uint8_t *const from = sor3_data(SOR3_ED(k_colours_3669e) + 8u * next_step(0xFF8807, 2u), 8u);
    colours(0xFFFA48, from, 2u);
    colours(0xFFFA4E, from + 4, 2u);
}

/* @routine $03676C */
void sor3_colours_3676c(void) {
    if (!tick(0xFF8804, 0x20u)) return;
    colours(0xFFFA74, sor3_data(SOR3_ED(k_colours_3676c) + 12u * next_step(0xFF8805, 2u), 12u), 6u);
}

/* @routine $0368E6 */
void sor3_colours_368e6(void) {
    if (!tick(0xFF8804, 3u)) return;
    const uint8_t *const from = sor3_data(SOR3_ED(k_colours_368e6) + 8u * next_step(0xFF8805, 2u), 8u);
    colours(0xFFFA5C, from, 2u);
    colours(0xFFFA7C, from + 4, 2u);
}

/* @routine $036958
 * While $FF8814 is neither 0 nor 2: nine colours that change twice, every 32 frames. Then the
 * object at $FFEB80 is hidden and $FF8814 is 2. */
void sor3_colours_36958(void) {
    const uint8_t state = sor3_r8(0xFF8814);
    if (state == 0u || state == 2u) return;
    if (sor3_r8(0xFF8806) == 0u) {
        const uint8_t step = (uint8_t)(sor3_r8(0xFF8807) + 1u);
        sor3_w8(0xFF8807, step);
        if (step == 3u) {
            sor3_w8(0xFF8814, 2u);
            sor3_w8(0xFFEB9E, sor3_r8(0xFFEB9E) & 0xEFu);
            return;
        }
        sor3_w8(0xFFF500, 1u);
        colours(0xFFFA44, sor3_data(SOR3_ED(k_colours_36958) + 18u * step, 18u), 9u);
    }
    (void)tick(0xFF8806, 0x20u);
}

/* @routine $038146 */
void sor3_colours_38146(void) {
    if (!tick(0xFF8809, 8u)) return;
    colours(0xFFFA5E, sor3_data(SOR3_ED(k_colours_38146) + 2u * next_step(0xFF880A, 6u), 2u), 1u);
}

/* @routine $0381A2 */
void sor3_colours_381a2(void) {
    if (!tick(0xFF8804, 8u)) return;
    colours(0xFFFA74, sor3_data(SOR3_ED(k_colours_381a2) + 2u * next_step(0xFF8805, 12u), 2u), 1u);
}

/* @routine $0394CE
 * Two colours that change places. */
void sor3_colours_394ce(void) {
    if (!tick(0xFF8806, 8u)) return;
    const uint8_t step = sor3_r8(0xFF8807);
    sor3_w8(0xFF8807, step ^ 1u);
    sor3_w8(0xFFF500, 1u);
    sor3_w16(0xFFFA5C, (step & 1u) != 0u ? 0x0ACCu : 0x0244u);
    sor3_w16(0xFFFA5E, (step & 1u) != 0u ? 0x0244u : 0x0ACCu);
}

/* @routine $036D4C */
void sor3_lines_clear(void) {
    for (uint32_t i = 0u; i < 0x400u; i += 4u) sor3_w16(0xFF8E00 + i, 0u);
    memset(&g_wram[0x92A0], 0, 0x400u);
}

/* @routine $036E8E
 * 36 lines go on at the near plane's speed, two by two a bit faster and a bit slower; much more
 * so when $FF8815 is set. */
void sor3_lines_apart(void) {
    const uint32_t speed = sor3_r32(0xFF8888);
    const uint32_t more = sor3_r8(0xFF8815) != 0u ? 8u << 12 : 2u << 12;
    for (uint32_t i = 0u; i < 36u; i++) {
        const uint32_t line = 0xFF92A0 + 4u * i;
        sor3_w32(line, sor3_r32(line) - ((i & 2u) == 0u ? speed + more : speed - more));
        sor3_w16(0xFF8EC2 + 4u * i, sor3_r16(line));
    }
}

void sor3_thing_base(uint32_t object, uint16_t tile, uint16_t kind, uint8_t flags) {
    sor3_w16(object + 0x38u, 0u);
    sor3_w16(object + 0x3Cu, 0u);
    sor3_w16(object + 0x0Au, tile);
    sor3_w16(object + 0x0Cu, kind);
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | flags);
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) | 0x80u);
}

void sor3_thing_at(uint32_t object, uint16_t x, uint16_t y) {
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w16(object + 0x40u, x);
    sor3_w16(object + 0x44u, y);
}

static void hide(uint32_t object) { sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xEFu); }

/* @routine $03896C
 * Hide a thing that is out of the picture, or (but for kind $AE) at $6DC of the way; one that
 * has left upwards begins anew. */
void sor3_thing_shown(uint32_t object) {
    const uint16_t x = sor3_r16(object + 0x40u);
    if (sor3_r16(object + 0x0Cu) != 0xAEu && (int16_t)x >= 0x6DC) {
        hide(object);
        return;
    }
    if ((int16_t)sor3_r16(object + 0x44u) < -16) {
        sor3_w16(object + 0x44u, 0x50u);
        sor3_w32(object + 0x74u, 3u << 15);
        hide(object);
    }
    const int16_t in_picture = (int16_t)(uint16_t)(x - sor3_r16(0xFFF710));
    if (in_picture <= -32 || in_picture >= 0x160) hide(object);
}

/* @routine $038AA8 */
void sor3_thing_38aa8(uint32_t object) {
    sor3_thing_base(object, 0xE1EDu, 0xB2u, 0x14u);
    const uint32_t x = sor3_r32(0xFF88A8);
    sor3_thing_at(object, (uint16_t)((x >> 16) + 0x36u), 0x62u);
    sor3_w16(object + 0x42u, (uint16_t)x);
    sor3_w16(object + 0x46u, 0u);
}

/* @routine $0395C8
 * While $FF8815 is set: give an object a speed for 254 frames, then hide it. */
void sor3_thing_leave(uint32_t object, uint32_t speed) {
    if (sor3_r8(0xFF8815) == 0u) return;
    const uint8_t time = (uint8_t)(sor3_r8(0xFF8806) + 1u);
    if (time != 0xFFu) {
        sor3_w8(0xFF8806, time);
        sor3_w32(object + 0x50u, speed);
        return;
    }
    sor3_w8(0xFF8806, 0u);
    sor3_w8(0xFF8815, 2u);
    hide(object);
}

/* @routine $03A30C */
void sor3_lines_add(uint32_t at, uint16_t add) {
    for (uint32_t i = 0u; i < 0x80u; i += 0x20u) sor3_w16(at + i, (uint16_t)(sor3_r16(at + i) + add));
}

/* One plane's step: the speed changes, and it does not go below 0. */
static void sway(uint32_t place, uint32_t change, uint32_t scroll) {
    const uint32_t speed = sor3_r32(place + 8u) + change;
    const uint32_t to = sor3_r32(place) + speed;
    const bool below = (to & 0x80000000u) != 0u;
    sor3_w32(place + 8u, below ? 0u : speed);
    sor3_w32(place, below ? to & 0xFFFFu : to);
    sor3_w16(scroll, sor3_r16(place));
}

/* @routine $03A31C
 * Both planes go up and down by turns of two frames ($FF8841). */
void sor3_planes_sway(void) {
    const uint32_t change = (sor3_r8(0xFF8841) & 2u) != 0u ? 1u << 16 : 0u - (1u << 16);
    sway(0xFF8894, change, 0xFF9200);
    sway(0xFF8884, change, 0xFF9202);
}

/* @routine $03A44A */
void sor3_thing_3a44a(uint32_t object) {
    sor3_thing_base(object, 0x4140u, 0xA4u, 6u);
    sor3_thing_at(object, 0x1C0u, 0x38u);
}

/* @routine $03A4D0 */
void sor3_thing_3a4d0(uint32_t object) {
    sor3_thing_base(object, 0x4140u, 0xA6u, 6u);
    sor3_thing_at(object, 0x1E0u, 0x38u);
}

/* @routine $03A556 */
void sor3_thing_3a556(uint32_t object) {
    sor3_thing_base(object, 0x616Au, 0xCAu, 0x0Eu);
    hide(object);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    sor3_w16(object + 0x30u, 0x0Cu);
    sor3_w8(object + 0x5Bu, sor3_r8(object + 0x5Bu) | 0x10u);
    sor3_w8(object + 0x1Fu, 0u);
    sor3_w8(object + 0x34u, 0x94u);
    sor3_w16(object + 0x32u, 0x0101u);
}
