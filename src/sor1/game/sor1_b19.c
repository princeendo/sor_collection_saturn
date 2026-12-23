/* Batch 19: a player's start, two states of an object, the empty handler and a counter. */
#include "sor1_game.h"

/* @routine $00565C
 * Clear a player's score and set the lives ($FFFF20 or $FFFF23) from the option at
 * $FFFFCA: 1, 3, 5 ... With $FFFF35 set, the lives are that byte of the table at $005970,
 * and the original writes them at its caller's A1, `cell`, instead ($00542A passes
 * $FFFF26 or $FFFF27). */
void sor1_player_lives_start(uint32_t player, uint32_t cell) {
    const bool first = (player & 0xFFFFu) == 0xB800u;
    sor1_w32(first ? 0xFFFF08u : 0xFFFF10u, 0u);
    const uint8_t choice = sor1_r8(0xFFFF35u);
    if (choice != 0u) sor1_w8(cell, sor1_data(0x005970u + choice, 1u)[0]);
    else sor1_w8(first ? 0xFFFF20u : 0xFFFF23u, (uint8_t)(sor1_r16(0xFFFFCAu) * 2u + 1u));
}

/* Give an object a state (+$30), a depth speed (+$20), and bit 2 of +1. */
static void state_set(uint32_t object, uint8_t state, uint32_t speed) {
    sor1_w8(object + 0x30u, state);
    sor1_w32(object + 0x20u, speed);
    sor1_w8(object + 1u, sor1_r8(object + 1u) | 4u);
}

/* @routine $0072F4
 * State 4 of the object of $007214: wait for $FFFB1A to be 1, then state 6. */
void sor1_wait_state_6(uint32_t object) {
    if (sor1_r16(0xFFFB1Au) == 1u) state_set(object, 6u, 0xFFFC0000u);
}

/* @routine $00733A
 * State 7 of the same object: count +$50 down, then state 8. */
void sor1_wait_state_8(uint32_t object) {
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x50u) - 1u);
    sor1_w8(object + 0x50u, left);
    if (left == 0u) state_set(object, 8u, 0x00018000u);
}

/* @routine $00B36A
 * The handler of the unused object kinds in the table at $00B236: nothing. */
void sor1_object_none(uint32_t object) { (void)object; }

/* @routine $010690
 * Add 1 to the byte at `counter`; above `last` it starts again from `first`. The caller
 * tests the new value (D0). */
uint8_t sor1_count_round(uint32_t counter, uint8_t first, uint8_t last) {
    uint8_t value = (uint8_t)(sor1_r8(counter) + 1u);
    if (value > last) value = first;
    sor1_w8(counter, value);
    return value;
}
