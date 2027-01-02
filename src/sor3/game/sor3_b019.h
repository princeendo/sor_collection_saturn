#ifndef SOR3_B019_H
#define SOR3_B019_H

/* Batch 19: colours that change in a stage, its layers, and objects that a stage sets up. */
#include "sor3_game.h"

/* No rows: what the colour routines and the object set-ups of batches 19 to 21 have alike. */

/* The colours are 64 words at $FFFA00; $FFF500 asks for them to be sent. */
static inline void sor3_colour(uint32_t n, const uint8_t *from) {
    sor3_w16(0xFFFA00u + 2u * n, sor3_be16(from));
}
static inline void sor3_colours_send(void) { sor3_w8(0xFFF500, 1u); }

/* One frame on: true in the first of every `frames`. */
static inline bool sor3_due(uint32_t counter, uint32_t frames) {
    const uint32_t now = sor3_r8(counter), then = (now + 1u) & 0xFFu;
    sor3_w8(counter, (uint8_t)(then == frames ? 0u : then));
    return now == 0u;
}

/* The next of `steps` steps. */
static inline uint32_t sor3_step_on(uint32_t at, uint32_t steps) {
    uint32_t step = (sor3_r8(at) + 1u) & 0xFFu;
    if (step == steps) step = 0u;
    sor3_w8(at, (uint8_t)step);
    return step;
}

/* The other one of two steps. */
static inline uint32_t sor3_step_other(uint32_t at) {
    const uint32_t step = sor3_r8(at) ^ 1u;
    sor3_w8(at, (uint8_t)step);
    return step;
}

/* Bits of an object's byte. */
static inline void sor3_bits_on(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }
static inline void sor3_bits_off(uint32_t at, uint8_t bits) { sor3_w8(at, (uint8_t)(sor3_r8(at) & ~(uint32_t)bits)); }

/* An object's place, x and y. */
static inline void sor3_place(uint32_t object, uint16_t x, uint16_t y) {
    sor3_w16(object + 0x40u, x);
    sor3_w16(object + 0x44u, y);
}

void sor3_scenery(uint32_t object, uint16_t look, uint8_t flags);
void sor3_scenery_new(uint32_t object, uint16_t kind, uint16_t look, uint8_t flags);

void sor3_stage_colour_03B68A(void);
void sor3_stage_colour_03B6D0(void);
void sor3_stage_colour_03B806(void);
void sor3_stage_colour_03B862(void);
void sor3_cells_front_03B8DC(uint32_t cells);
void sor3_layers_back_03B8EC(void);
void sor3_scenery_03BD7A(uint32_t object);
void sor3_scenery_03BDC6(uint32_t object);
void sor3_stage_colour_03D154(void);
void sor3_stage_fade_03D18A(void);
void sor3_stage_colour_03DA7C(void);
void sor3_stage_colour_03DBA8(void);
void sor3_stage_bounds_03DC3C(uint16_t from);
void sor3_stage_bounds_03DC8E(void);
void sor3_stage_bounds_03DDC8(void);
void sor3_scenery_03DEDA(uint32_t object);
void sor3_scenery_03E16E(uint32_t object);
void sor3_scenery_03E2AC(uint32_t object);
void sor3_scenery_03E89C(uint32_t object);
void sor3_scenery_03E99C(uint32_t object);
void sor3_scenery_03EBBC(uint32_t object);
void sor3_to_player_03ED08(uint32_t object);
uint32_t sor3_words_03FB0C(uint32_t to, uint16_t value, uint16_t step); /* where it ended */
void sor3_stage_colours_03FEEA(void);

#endif
