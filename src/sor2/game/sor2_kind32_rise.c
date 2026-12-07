/*
 * Enemy kind $32 (table $01F626): its first state, which sets it up by
 * its level and raises it $110 pixels, and the state that waits up there
 * until it drops (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_SCREEN_Y = 0x06u,  /* long: the screen copy of Y */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte */
    OBJ_Y = 0x24u,         /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7 */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_PARAMS_C0 = 0xC0u, /* 8 bytes from LEVEL_PARAMS_C0 */
    OBJ_MOVE = 0xCEu,      /* word: nonzero, drop */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 3; bit 4: no area move this frame */
    OBJ_LEVEL = 0xDFu,     /* byte: 0-5 (above 5 counts as 5) */
    OBJ_PARAMS_E0 = 0xE0u, /* 32 bytes from LEVEL_PARAMS_E0 */
    LEVEL_PARAMS_E0 = 0x01F710u, /* 32 bytes a level */
    LEVEL_PARAMS_C0 = 0x01F7D0u, /* 8 bytes a level */
    LEVEL_MAX = 5u,
    RISE = 0x01100000u,    /* 16.16: $110 pixels */
    DROP_Y = 0x00100000u,
};

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }

static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/*
 * @routine $01FDFC
 *
 * Up above the stage: while +$CE is 0 it stays (bit 4 of +$DE set, no
 * area move). Otherwise it drops: +$1E = $9C, the height +$5E cleared,
 * the screen copy +$06 back down $110 pixels and Y +$24 down $10 (16.16
 * longs), the animation $44 (facing kept) and state $3A. The dispatcher
 * and $01F69A, which falls into it, read no register it leaves.
 */
void sor2_kind32_wait_up_state(uint32_t self) {
    if (sor2_r16(self + OBJ_MOVE) == 0u) {
        set8(self + OBJ_FLAGS_DE, 0x10u);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_1E, 0x9Cu);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_SCREEN_Y, sor2_r32(self + OBJ_SCREEN_Y) - RISE);
    sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + DROP_Y);
    set_anim(self, 0x44u);
    sor2_w16(self + OBJ_STATE, 0x3Au);
}

/*
 * @routine $01F69A
 *
 * The first state: with the level l = +$DF (at most 5, unsigned), the
 * 32 bytes at LEVEL_PARAMS_E0 + 32 * l go to +$E0 and the 8 at
 * LEVEL_PARAMS_C0 + 8 * l to +$C0. Then +$CE is cleared, bit 3 of +$DE
 * set, bit 7 of +$49 cleared, state $20, the animation $42 (facing
 * kept), the height +$5E = $01100000 and the screen copy +$06 up by the
 * same, and it falls into $01FDFC (which, with +$CE now 0, sets bit 4 of
 * +$DE). The dispatcher reads no register it leaves.
 */
void sor2_kind32_start_state(uint32_t self) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > LEVEL_MAX) level = LEVEL_MAX;
    const uint8_t *e0 = sor2_data(LEVEL_PARAMS_E0 + 32u * level, 32u);
    for (unsigned i = 0; i < 32u; i++) sor2_w8(self + OBJ_PARAMS_E0 + i, e0[i]);
    const uint8_t *c0 = sor2_data(LEVEL_PARAMS_C0 + 8u * level, 8u);
    for (unsigned i = 0; i < 8u; i++) sor2_w8(self + OBJ_PARAMS_C0 + i, c0[i]);
    sor2_w16(self + OBJ_MOVE, 0u);
    set8(self + OBJ_FLAGS_DE, 0x08u);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    sor2_w16(self + OBJ_STATE, 0x20u);
    set_anim(self, 0x42u);
    sor2_w32(self + OBJ_HEIGHT, RISE);
    sor2_w32(self + OBJ_SCREEN_Y, sor2_r32(self + OBJ_SCREEN_Y) + RISE);
    sor2_kind32_wait_up_state(self);
}
