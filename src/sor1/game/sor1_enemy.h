/* What the enemies of the street (batches 72 to 76) share: their fields. */
#ifndef SOR1_ENEMY_H
#define SOR1_ENEMY_H

#include "sor1_game.h"

static inline uint16_t negated(uint16_t value) { return (uint16_t)(0u - value); }
static inline uint32_t object_at(uint32_t at) { return 0xFF0000u | sor1_r16(at); }
static inline void state(uint32_t enemy, uint16_t next) { sor1_w16(enemy + 0x30u, next); }
static inline bool flag(uint32_t enemy, uint8_t bit) { return (sor1_r8(enemy + 0x31u) & bit) != 0u; }
static inline void flag_clear(uint32_t enemy, uint8_t bit) {
    sor1_w8(enemy + 0x31u, sor1_r8(enemy + 0x31u) & (uint8_t)~bit);
}
static inline bool faces_left(uint32_t enemy) { return (sor1_r8(enemy + 9u) & 2u) != 0u; }
static inline void turn(uint32_t enemy) { sor1_w8(enemy + 9u, sor1_r8(enemy + 9u) ^ 2u); }
static inline void frame(uint32_t enemy, uint8_t number) { sor1_w8(enemy + 0x0Au, number); }

/* Set a flag of the state (+$31); true the first time. */
static inline bool once(uint32_t enemy, uint8_t bit) {
    const uint8_t flags = sor1_r8(enemy + 0x31u);
    sor1_w8(enemy + 0x31u, flags | bit);
    return (flags & bit) == 0u;
}

/* Whether the frames go on by themselves (bit 2 of +1). */
static inline void frames_go(uint32_t enemy, bool on) {
    const uint8_t flags = sor1_r8(enemy + 1u);
    sor1_w8(enemy + 1u, (uint8_t)(on ? flags | 4u : flags & 0xFBu));
}

/* Count the byte at `at` down; true at 0. */
static inline bool counted(uint32_t at) {
    const uint8_t left = (uint8_t)(sor1_r8(at) - 1u);
    sor1_w8(at, left);
    return left == 0u;
}

/* Take the strength (+$34) of the blow of `by` from an enemy's (+$32); true below 0. */
static inline bool weakened(uint32_t enemy, uint32_t by) {
    const uint16_t left = (uint16_t)(sor1_r16(enemy + 0x32u) - sor1_r8(by + 0x34u));
    sor1_w16(enemy + 0x32u, left);
    return (left & 0x8000u) != 0u;
}

/* sor1_enemy_hit(), for callers that do not read its `kind`. */
static inline int8_t hit_by(uint32_t enemy) {
    uint8_t kind;
    return sor1_enemy_hit(enemy, &kind);
}

/* The other one of the last touch, and an enemy's target. */
static inline uint32_t other_of(uint32_t enemy) { return object_at(enemy + 0x3Eu); }
static inline uint32_t target_of(uint32_t enemy) { return object_at(enemy + 0x42u); }

/* Pixels between two objects, in X (`at` $10) or depth ($14). */
static inline uint16_t between(uint32_t a, uint32_t b, uint32_t at) {
    const uint16_t apart = (uint16_t)(sor1_r16(a + at) - sor1_r16(b + at));
    return (apart & 0x8000u) != 0u ? negated(apart) : apart;
}

static inline void place(uint32_t enemy) {
    uint16_t x;
    sor1_place_by_target(enemy, &x);
}

/* A walk's step, or `next` when the enemy is at its place. */
static inline void go_or(uint32_t enemy, uint16_t next) {
    if (sor1_go_to_place(enemy)) state(enemy, next);
    else (void)sor1_enemy_walk(enemy);
}

/* A speed in X, the way the enemy faces. */
static inline void dash(uint32_t enemy, uint32_t speed) {
    sor1_w32(enemy + 0x1Cu, faces_left(enemy) ? 0u - speed : speed);
}

/* Whether a target is in one of the states from $54 to $5C. */
static inline bool is_down(uint8_t now) { return (uint8_t)(now - 0x54u) < 9u; }

/* The state (+$30 & $FE) of the target. */
static inline uint8_t target_state(uint32_t enemy) { return sor1_r8(target_of(enemy) + 0x30u) & 0xFEu; }

/* State 0: an enemy of kind `hidden` (the low half of +$40) starts out of sight (bit 0 of +1). */
static inline void starts(uint32_t enemy, uint8_t hidden) {
    (void)sor1_enemy_start(enemy);
    const uint8_t flags = sor1_r8(enemy + 1u);
    if ((flags & 1u) == 0u && (sor1_r8(enemy + 0x40u) & 0x0Fu) == hidden) sor1_w8(enemy + 1u, flags | 1u);
}

/* State 1: the state for its kind, from the words at `states`, once it has a target. */
static inline void chooses(uint32_t enemy, uint32_t states) {
    if (sor1_aim(enemy)) sor1_enemy_state_by_kind(enemy, states);
}

#endif
