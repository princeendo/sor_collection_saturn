/*
 * Enemy kind $32 (50) (M2.2c): the handler for state $26 of its table at
 * $01F626, which the enemy dispatcher ($00DD9E) reaches in Stage 8.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_SPEED_X = 0x2Au,    /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_FLAGS_48 = 0x48u,   /* bit 0 */
    OBJ_FLAGS_49 = 0x49u,   /* bit 2 hit, bit 6 */
    OBJ_CE = 0xCEu,         /* word: the move kind */
    OBJ_D0 = 0xD0u,         /* word: a countdown */
    SLIDE_SPEED = 0x00030000u,
    SLIDE_SLOWING = 0x00004000u,
};

/*
 * @routine $020174
 *
 * State $26 of kind $32: `self` (A2) slides back. +$49 bit 6 is cleared;
 * when bit 2 (hit) was set it is cleared too, with X speed +$2A =
 * $30000 and +$D0 + $0A. Then +$40 = +$2A (negated when facing left,
 * +$0F bit 0), and +$2A less $4000, 0 when that is negative. +$D0 counts
 * down; below 0, +$48 bit 0 is cleared, move kind +$CE = 7, +$D0 = 0,
 * animation | 0 and state 2. The dispatcher reads no register it leaves.
 */
void sor2_kind50_slide(uint32_t self) {
    uint8_t f = sor2_r8(self + OBJ_FLAGS_49);
    f = (uint8_t)(f & ~0x40u);
    const bool hit = (f & 0x04u) != 0u;
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(f & ~0x04u));
    if (hit) {
        sor2_w32(self + OBJ_SPEED_X, SLIDE_SPEED);
        sor2_w16(self + OBJ_D0, (uint16_t)(sor2_r16(self + OBJ_D0) + 0x0Au));
    }
    sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_X) - SLIDE_SLOWING;
    sor2_w32(self + OBJ_SPEED_X, (speed & 0x80000000u) != 0u ? 0u : speed);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
        sor2_w32(self + OBJ_LAST_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_LAST_SPEED_X)));
    }
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_D0) - 1u);
    sor2_w16(self + OBJ_D0, n);
    if ((n & 0x8000u) == 0u) return;
    sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & ~0x01u));
    sor2_w16(self + OBJ_CE, 7u);
    sor2_w16(self + OBJ_D0, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}
