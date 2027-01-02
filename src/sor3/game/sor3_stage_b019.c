/* Colours that change in a stage, its bounds, and objects that a stage sets up. */
#include "sor3_b019.h"

/* A stage's two pairs of a counter of frames and a step. */
enum { COUNT_A = 0xFF8804, STEP_A = 0xFF8805, COUNT_B = 0xFF8806, STEP_B = 0xFF8807 };
enum { COLOURS = 0xFFFA00 };
enum { BOUND_LEFT = 0xFF8862, BOUND_RIGHT = 0xFF8864, STAGE_WAY = 0xFF8815 };

SOR3_ADDR(k_colour_03B68A, 0x03B6CC, 0x03C982, 0x03B6CC);

/* @routine $03B68A
 * One colour changes between two, every 32 frames. */
void sor3_stage_colour_03B68A(void) {
    if (!sor3_due(COUNT_B, 0x20u)) return;
    sor3_colours_send();
    sor3_colour(47u, sor3_data(SOR3_ED(k_colour_03B68A) + 2u * sor3_step_other(STEP_B), 2u));
}

SOR3_ADDR(k_colour_03B6D0, 0x03B720, 0x03C9D6, 0x03B720);

/* @routine $03B6D0
 * One colour goes through 14, every 8 frames. */
void sor3_stage_colour_03B6D0(void) {
    if (!sor3_due(COUNT_A, 8u)) return;
    sor3_colours_send();
    sor3_colour(42u, sor3_data(SOR3_ED(k_colour_03B6D0) + 2u * sor3_step_on(STEP_A, 14u), 2u));
}

SOR3_ADDR(k_colour_03B806, 0x03B856, 0x03CB0C, 0x03B856);

/* @routine $03B806
 * Three colours change between two sets, every 2 frames. */
void sor3_stage_colour_03B806(void) {
    if (!sor3_due(COUNT_A, 2u)) return;
    sor3_colours_send();
    const uint8_t *const set = sor3_data(SOR3_ED(k_colour_03B806) + 6u * sor3_step_other(STEP_A), 6u);
    sor3_colour(35u, set);
    sor3_colour(36u, set + 2);
    sor3_colour(47u, set + 4);
}

SOR3_ADDR(k_colour_03B862, 0x03B8B2, 0x03CB68, 0x03B8B2);

/* @routine $03B862
 * Three other colours, in the same way. */
void sor3_stage_colour_03B862(void) {
    if (!sor3_due(COUNT_A, 2u)) return;
    sor3_colours_send();
    const uint8_t *const set = sor3_data(SOR3_ED(k_colour_03B862) + 6u * sor3_step_other(STEP_A), 6u);
    sor3_colour(60u, set);
    sor3_colour(61u, set + 2);
    sor3_colour(63u, set + 4);
}

/* @routine $03B8EC
 * A layer goes back by the stage's speed, and five strips of 8 lines take its place. */
void sor3_layers_back_03B8EC(void) {
    const uint32_t place = sor3_r32(0xFF88A4) - sor3_r32(0xFF8898);
    sor3_w32(0xFF88A4, place);
    for (uint32_t strip = 0xFF8E00; strip <= 0xFF8E80; strip += 0x20u) sor3_w16(strip, (uint16_t)(place >> 16));
}

/* What all objects that a stage sets up here have alike: they stand still on the ground and start
 * their animation anew. */
void sor3_scenery(uint32_t object, uint16_t look, uint8_t flags) {
    sor3_w16(object + 0x38u, 0u);
    sor3_w16(object + 0x3Cu, 0u);
    sor3_w16(object + 0x0Au, look);
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_bits_on(object + 0x1Eu, flags);
    sor3_bits_on(object + 0x5Au, 0x80u);
}

/* The same with a kind, its first animation and state 2. */
void sor3_scenery_new(uint32_t object, uint16_t kind, uint16_t look, uint8_t flags) {
    sor3_scenery(object, look, flags);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Cu, kind);
    sor3_w16(object + 0x0Eu, 0u);
}

/* @routine $03BD7A
 * An object of kind $E4; the caller gives its place, speeds and animation. */
void sor3_scenery_03BD7A(uint32_t object) {
    sor3_scenery(object, 0x4131u, 0x1Eu);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Cu, 0xE4u);
    sor3_w32(object + 0x48u, 0u);
    sor3_w16(object + 0x7Cu, 0u);
}

SOR3_ADDR(k_colour_03D154, 0x03D17A, 0x03E430, 0x03D17A);

/* @routine $03D154
 * Three colours change between two sets, every frame. */
void sor3_stage_colour_03D154(void) {
    sor3_colours_send();
    const uint8_t *const set = sor3_data(SOR3_ED(k_colour_03D154) + 8u * sor3_step_other(COUNT_A), 6u);
    sor3_colour(34u, set);
    sor3_colour(35u, set + 2);
    sor3_colour(36u, set + 4);
}

/* What is added to each colour in eight steps: four up, four down. */
SOR3_ADDR(k_fade, 0x03D212, 0x03E4C8, 0x03D212);

/* @routine $03D18A
 * 32 colours get brighter and darker, every 8 frames: up as long as the red is not full, down
 * as long as the colour is not the stage's own again. */
void sor3_stage_fade_03D18A(void) {
    if (!sor3_due(STEP_B, 8u)) return;
    uint32_t step = (sor3_r8(0xFF8809) + 2u) & 0xFFu;
    if (step == 0x10u) step = 0u;
    sor3_w8(0xFF8809, (uint8_t)step);
    sor3_colours_send();
    const uint32_t more = sor3_be16(sor3_data(SOR3_ED(k_fade) + step, 2u));
    for (uint32_t at = COLOURS + 0x40u; at < COLOURS + 0x80u; at += 2u) {
        const uint32_t now = sor3_r16(at);
        const bool end = (more & 0x8000u) == 0u ? (now & 0x0Eu) == 0x0Eu : now == sor3_r16(at + 0x80u);
        if (!end) sor3_w16(at, (uint16_t)(now + more));
    }
}

SOR3_ADDR(k_colour_03DA7C, 0x03DABE, 0x03ED74, 0x03DABE);

/* @routine $03DA7C
 * Two colours change between two sets, every 16 frames. */
void sor3_stage_colour_03DA7C(void) {
    if (!sor3_due(COUNT_A, 0x10u)) return;
    sor3_colours_send();
    const uint8_t *const set = sor3_data(SOR3_ED(k_colour_03DA7C) + 4u * sor3_step_other(STEP_A), 4u);
    sor3_colour(59u, set);
    sor3_colour(60u, set + 2);
}

SOR3_ADDR(k_colour_03DBA8, 0x03DC00, 0x03EEB6, 0x03DC00);

/* @routine $03DBA8
 * Three colours go through ten sets, every 16 frames. */
void sor3_stage_colour_03DBA8(void) {
    if (!sor3_due(COUNT_B, 0x10u)) return;
    sor3_colours_send();
    const uint8_t *const set = sor3_data(SOR3_ED(k_colour_03DBA8) + 6u * sor3_step_on(STEP_B, 10u), 6u);
    sor3_colour(61u, set);
    sor3_colour(62u, set + 2);
    sor3_colour(63u, set + 4);
}

/* Left and right bound for each way into the stage, at its start and at $6C0. */
SOR3_ADDR(k_bounds_start, 0x03DC56, 0x03EF0C, 0x03DC56);
SOR3_ADDR(k_bounds_6C0, 0x03DC6C, 0x03EF22, 0x03DC6C);

/* @routine $03DC3C
 * The stage's bounds at the two places where it can begin; `from` is twice the way in. */
void sor3_stage_bounds_03DC3C(uint16_t from) {
    const uint32_t place = sor3_r16(0xFF8880);
    if (place != 0u && place != 0x6C0u) return;
    const uint32_t table = place == 0u ? SOR3_ED(k_bounds_start) : SOR3_ED(k_bounds_6C0);
    const uint8_t *const bounds = sor3_data(table + (uint32_t)(int32_t)(int16_t)(uint16_t)(2u * from), 4u);
    sor3_w16(BOUND_LEFT, sor3_be16(bounds));
    sor3_w16(BOUND_RIGHT, sor3_be16(bounds + 2));
}

/* @routine $03DDC8
 * Going right past $180 closes the way back there; going left past $540 closes the way on. Where
 * the stage goes both ways (3), each of them closes both. */
void sor3_stage_bounds_03DDC8(void) {
    const int32_t now = (int16_t)sor3_r16(0xFF8890);
    const int32_t then = (int16_t)(uint16_t)((sor3_r32(0xFF8890) + sor3_r32(0xFF8898)) >> 16);
    const uint32_t way = sor3_r8(STAGE_WAY);
    if (now < 0x180 && then >= 0x180) {
        sor3_w16(BOUND_LEFT, 0x180u);
        if (way == 3u) sor3_w16(BOUND_RIGHT, 0x540u);
    }
    if (way != 1u && now > 0x540 && then <= 0x540) {
        sor3_w16(BOUND_RIGHT, 0x540u);
        if (way == 3u) sor3_w16(BOUND_LEFT, 0x180u);
    }
}

/* @routine $03DEDA
 * An object of kind $CC at y $73; the caller gives its x. */
void sor3_scenery_03DEDA(uint32_t object) {
    sor3_scenery_new(object, 0xCCu, 0x0180u, 0x1Cu);
    sor3_w16(object + 0x44u, 0x73u);
}

/* @routine $03E89C
 * An object for which the caller gives the kind, place and speeds. */
void sor3_scenery_03E89C(uint32_t object) {
    sor3_scenery(object, 0x6104u, 0x16u);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w16(object + 0x7Cu, 0u);
}

/* @routine $03E99C
 * An object of kind $104 that can be hit, in front; the caller gives its place and state. */
void sor3_scenery_03E99C(uint32_t object) {
    sor3_scenery(object, 0x81D1u, 0x1Cu);
    sor3_w16(object + 0x0Cu, 0x104u);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_bits_on(object + 0x58u, 0x80u);
    sor3_w16(object + 0x30u, 8u);
    sor3_bits_off(object + 0x5Au, 0x20u);
}

/* How far a player is, in x and y together, as a signed word. */
static int16_t distance(uint32_t player, uint32_t x, uint32_t y) {
    uint32_t dx = (sor3_r16(player + 0x40u) - x) & 0xFFFFu, dy = (sor3_r16(player + 0x44u) - y) & 0xFFFFu;
    if (dx >= 0x8000u) dx = 0u - dx;
    if (dy >= 0x8000u) dy = 0u - dy;
    return (int16_t)(uint16_t)(dx + dy);
}

/* The speed that leads from `here` to `there`. */
static uint32_t towards(uint32_t here, uint32_t there, uint32_t speed) {
    if (here == there) return 0u;
    return (int16_t)(uint16_t)here > (int16_t)(uint16_t)there ? 0u - speed : speed;
}

/* @routine $03ED08
 * The object's speeds lead to the nearer player who is alive, player 1 if they are as near: +$70
 * along x or y alone, and +$74 in both if it has to go in both. */
void sor3_to_player_03ED08(uint32_t object) {
    const uint32_t x = sor3_r16(object + 0x40u), y = sor3_r16(object + 0x44u);
    const uint32_t first = 0xFFDF00u, second = 0xFFE000u;
    const bool one = sor3_r16(first) < 0x58u, two = sor3_r16(second) < 0x58u;
    uint32_t speed_x = 0u, speed_y = 0u;
    if (one || two) {
        const bool nearer = one && two && distance(second, x, y) < distance(first, x, y);
        const uint32_t player = !one || nearer ? second : first;
        const uint32_t straight = sor3_r32(object + 0x70u), slanted = sor3_r32(object + 0x74u);
        speed_x = towards(x, sor3_r16(player + 0x40u), straight);
        speed_y = towards(y, sor3_r16(player + 0x44u), straight);
        if (speed_x != 0u && speed_y != 0u) {
            speed_x = (speed_x & 0x80000000u) != 0u ? 0u - slanted : slanted;
            speed_y = (speed_y & 0x80000000u) != 0u ? 0u - slanted : slanted;
        }
    }
    sor3_w32(object + 0x50u, speed_x);
    sor3_w32(object + 0x54u, speed_y);
}
