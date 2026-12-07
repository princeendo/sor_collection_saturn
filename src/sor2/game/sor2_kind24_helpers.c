/*
 * Kind $24 enemies (state table $011DB0, Stage 4 on): helpers its state
 * handlers share (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_SPEED_2E = 0x2Eu, /* long */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_SPEED_Y = 0x44u,  /* long */
    OBJ_WAIT_4A = 0x4Au,  /* byte: frames to wait */
    OBJ_HEIGHT = 0x5Eu,   /* long: the height above the shadow */
    OBJ_RISE = 0xAAu,     /* long: the height's speed */
    GRAVITY = 0x4000u,
};

/*
 * @routine $012796
 *
 * One frame of a kind $24 jump: the speeds +$40 = +$2A and +$44 = +$2E,
 * the height +$5E += the rise +$AA, then +$AA += $4000. Its callers
 * ($0126FA, $01270A, $01272C) test +$5E and read no register it leaves.
 */
void sor2_kind24_jump_step(uint32_t self) {
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    sor2_w32(self + OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_2E));
    const uint32_t rise = sor2_r32(self + OBJ_RISE);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + rise);
    sor2_w32(self + OBJ_RISE, rise + GRAVITY);
}

/*
 * @inside $0127B4 (no @routine tag: it returns past its caller)
 *
 * A kind $24 wait: while +$4A is nonzero it counts down and the original
 * returns past its caller (ADDQ #4,A7), so true here means the caller
 * returns at once. At 0: false. Its eight callers ($012482, $0124AE,
 * $01260E, $012706, $012728, $0127F2 ...) are not lifted yet; no replay
 * can stop at its return past them, so it has no spec of its own and is
 * checked through theirs.
 */
bool sor2_kind24_wait(uint32_t self) {
    const uint8_t wait = sor2_r8(self + OBJ_WAIT_4A);
    if (wait == 0u) return false;
    sor2_w8(self + OBJ_WAIT_4A, (uint8_t)(wait - 1u));
    return true;
}

/*
 * @routine $0127C2
 *
 * `num` / `den` (D4.W / D5.W, unsigned) as a 16.16 fraction: the whole
 * quotient in the high word, the remainder's fraction (remainder * $10000
 * / den) in the low word. With den 0 it is num (the original skips the
 * divides). Its callers ($0126AA, $0126C0) read D4 alone.
 */
uint32_t sor2_kind24_ratio(uint16_t num, uint16_t den) {
    if (den == 0u) return num;
    const uint32_t whole = (uint32_t)num / den;
    const uint32_t rem = (uint32_t)num % den;
    return whole << 16 | (uint16_t)((rem << 16) / den);
}
