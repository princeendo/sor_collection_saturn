#include "sor3_b006.h"

SOR3_COLD_CODE

enum { STEPS = 0xC0u, TIME = 0xC1u, MOVES = 0xB5u };
enum { UP = 1u, DOWN = 2u };

/* The pad's bit for the way the player looks, and for the other way. */
static uint16_t ahead(uint32_t object) { return (sor3_r8(object + 0xFu) & 1u) != 0u ? 8u : 4u; }
static uint16_t back(uint32_t object) { return (sor3_r8(object + 0xFu) & 1u) != 0u ? 4u : 8u; }

static bool has(uint32_t object, uint8_t step) { return (sor3_r8(object + STEPS) & step) != 0u; }

/* One more part of the move: 20 frames for the next. */
static unsigned next(uint32_t object, uint8_t step, uint16_t *held) {
    sor3_w8(object + STEPS, sor3_r8(object + STEPS) | step);
    sor3_w8(object + TIME, 20u);
    *held &= 0xF0F0u;
    return 0u;
}

/* The move is complete. */
static unsigned done(uint32_t object, uint8_t move) {
    sor3_w8(object + STEPS, 0u);
    sor3_w8(object + MOVES, sor3_r8(object + MOVES) | move);
    return 2u;
}

/* @routine $00FA36
 * @routine $00FB2A
 * @routine $00FC08
 * Ahead again after the first time. */
unsigned sor3_input_ahead_twice(uint32_t object, uint16_t pads, uint16_t *held) {
    if ((pads & ahead(object)) == 0u) return 0u;
    return has(object, 2u) ? done(object, 1u) : next(object, 2u, held);
}

/* @routine $00FA64
 * Down, ahead. */
unsigned sor3_input_down_ahead(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 4u)) return (pads & ahead(object)) != 0u ? done(object, 2u) : 0u;
    return (pads & DOWN) != 0u ? next(object, 4u, held) : 0u;
}

/* @routine $00FA9A
 * Back, down, ahead. */
unsigned sor3_input_back_down_ahead(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 0x10u)) return (pads & ahead(object)) != 0u ? done(object, 4u) : 0u;
    if (has(object, 8u)) return (pads & DOWN) != 0u ? next(object, 0x10u, held) : 0u;
    return (pads & back(object)) != 0u ? next(object, 8u, held) : 0u;
}

/* @routine $00FB5A
 * Ahead, up. */
unsigned sor3_input_ahead_up(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 0x20u)) return (pads & UP) != 0u ? done(object, 2u) : 0u;
    return (pads & ahead(object)) != 0u ? next(object, 0x20u, held) : 0u;
}

/* @routine $00FB8A
 * Down, ahead, up. */
unsigned sor3_input_down_ahead_up(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 8u)) return (pads & UP) != 0u ? done(object, 4u) : 0u;
    if (has(object, 4u)) return (pads & ahead(object)) != 0u ? next(object, 8u, held) : 0u;
    return (pads & DOWN) != 0u ? next(object, 4u, held) : 0u;
}

/* @routine $00FC38
 * Ahead, down. */
unsigned sor3_input_ahead_down(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 4u)) return (pads & DOWN) != 0u ? done(object, 2u) : 0u;
    return (pads & ahead(object)) != 0u ? next(object, 4u, held) : 0u;
}

/* @routine $00FC68
 * Up, ahead, back. */
unsigned sor3_input_up_ahead_back(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 0x10u)) return (pads & back(object)) != 0u ? done(object, 4u) : 0u;
    if (has(object, 8u)) return (pads & ahead(object)) != 0u ? next(object, 0x10u, held) : 0u;
    return (pads & UP) != 0u ? next(object, 8u, held) : 0u;
}

/* @routine $00FCF2
 * Up, back, ahead. */
unsigned sor3_input_up_back_ahead(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 8u)) return (pads & ahead(object)) != 0u ? done(object, 4u) : 0u;
    if (has(object, 4u)) return (pads & back(object)) != 0u ? next(object, 8u, held) : 0u;
    return (pads & UP) != 0u ? next(object, 4u, held) : 0u;
}

/* @routine $00FD44
 * Back, up. */
unsigned sor3_input_back_up(uint32_t object, uint16_t pads, uint16_t *held) {
    if (has(object, 0x10u)) return (pads & UP) != 0u ? done(object, 2u) : 0u;
    return (pads & back(object)) != 0u ? next(object, 0x10u, held) : 0u;
}

/* @routine $00F7B6
 * Nothing. */
void sor3_player_f7b6(uint32_t object) { (void)object; }

/* @routine $00F7B8
 * Nothing. */
void sor3_player_f7b8(uint32_t object) { (void)object; }
