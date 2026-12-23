/* Batch 29: small explosions, a bonus counted into the score, and a drift. */
#include "sor1_game.h"

/* @routine $013A7A
 * Count +$54 down and, on every fourth call, make an object of type $37 near this one, up to
 * 31 pixels higher and 16 to its left to 47 to its right, or the other way round when it
 * faces left (+$59 is 1 then); its +$58 is a random number of 0 to 7. */
void sor1_burst_step(uint32_t object) {
    const uint16_t left = (uint16_t)(sor1_r16(object + 0x54u) - 1u);
    sor1_w16(object + 0x54u, left);
    uint32_t made;
    if ((left & 3u) != 3u || !sor1_object_find(1u, 0u, &made)) return;
    sor1_w8(made, 0x37u);
    for (uint32_t i = 0x10u; i <= 0x18u; i += 4u) sor1_w32(made + i, sor1_r32(object + i));
    sor1_w8(made + 0x5Au, 1u);
    sor1_w8(made + 0x58u, sor1_random() & 7u);
    sor1_w16(made + 0x18u, (uint16_t)(sor1_r16(made + 0x18u) - (sor1_random() & 0x1Fu)));
    uint16_t aside = (uint16_t)((sor1_random() & 0x3Fu) - 0x10u);
    if ((sor1_r8(object + 9u) & 2u) != 0u) {
        sor1_w8(made + 0x59u, 1u);
        aside = (uint16_t)-aside;
    }
    sor1_w16(made + 0x10u, (uint16_t)(sor1_r16(made + 0x10u) + aside));
}

/* @routine $018324
 * Add score entry `index` (D0) `times` (D6) times to the bytes before `end` (A4). The
 * original also leaves D0 as it was; a `times` of 0 is 65536 there and here. */
void sor1_score_add_times(uint32_t end, uint16_t index, uint16_t times) {
    do {
        sor1_score_add_entry(end, index);
    } while (--times != 0u);
}

/* @routine $007252
 * An object that drifts: the first call (bit 0 of +$31) chooses one of the eight speeds at
 * $00727A and sets bit 2 of +1. */
void sor1_state_drift_on(uint32_t object) {
    const uint8_t flags = sor1_r8(object + 0x31u);
    if ((flags & 1u) == 0u) {
        sor1_w8(object + 0x31u, flags | 1u);
        const uint32_t speed = 0x00727Au + (sor1_random() & 7u) * 2u;
        sor1_w32(object + 0x1Cu, (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(speed, 2u)));
        sor1_w8(object + 1u, sor1_r8(object + 1u) | 4u);
    }
    sor1_move(object);
}
