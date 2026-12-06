/*
 * The game's random numbers (M2.2b): one 16-bit state at $FFFCDA, which
 * $00DD12 seeds with $7F28 at a stage's start.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    RANDOM_STATE = 0xFFFFFCDAu, /* word */
};

/*
 * @routine $00F6B8
 *
 * The next random word: with s the state $FFFCDA, the bit shifted out of
 * (rol16(s, 2) ^ s) >> 1 (bit 0 of rol16(s, 2) ^ s) comes in at the
 * bottom of s << 1 (the original's ROL, EOR, LSR and ADDX); that is the
 * new state and the result (D0.W). It keeps D1 and the upper word of
 * D0, which two callers ($01D3AC, $01D3C6) read with the result as a
 * long; the others read D0.W or its low byte and no flag it leaves.
 */
uint16_t sor2_random(void) {
    const uint16_t s = sor2_r16(RANDOM_STATE);
    const uint16_t rol2 = (uint16_t)((uint16_t)(s << 2) | (uint16_t)(s >> 14));
    const uint16_t next = (uint16_t)((uint16_t)(s << 1) | ((rol2 ^ s) & 1u));
    sor2_w16(RANDOM_STATE, next);
    return next;
}

/* (random * n) >> 16, the original's MULU and SWAP: from 0 to n - 1. */
static uint16_t scaled(uint16_t n) {
    return (uint16_t)(((uint32_t)sor2_random() * n) >> 16);
}

/*
 * @routine $00F686
 *
 * A random number below n & $FF (D0.W, its low byte): 0 without a draw
 * when that is 0, else (the next random word ($00F6B8) * n) >> 16. The
 * result is D0.W; it keeps D1 and D0's upper word, which some callers
 * ($01375C) read with it as a long.
 */
uint16_t sor2_random_below8(uint16_t n) {
    n &= 0xFFu;
    return n == 0u ? 0u : scaled(n);
}

/*
 * @routine $00F6A0
 *
 * A random number below n (D0.W): 0 without a draw when n is 0, else
 * (the next random word ($00F6B8) * n) >> 16, in D0.W. It keeps D1 and
 * D0's upper word.
 */
uint16_t sor2_random_below(uint16_t n) {
    return n == 0u ? 0u : scaled(n);
}
