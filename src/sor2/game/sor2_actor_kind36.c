/*
 * Enemy kind $24 (table $011DB0; M2.2c, Stage 5 on).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FLAGS_49 = 0x49u, /* byte; bit 4: hit, bit 5: hit something */
    OBJ_C3 = 0xC3u,       /* byte */
    OBJ_C4 = 0xC4u,       /* byte */
    OBJ_MOVE_CE = 0xCEu,  /* word */
    OBJ_COUNT_D0 = 0xD0u, /* word */
};

/*
 * @routine $0123BE
 *
 * `self` (A2) stands: +$49 bits 4 and 5 cleared, +$CE and +$D0 cleared,
 * the bytes +$C3 and +$C4 cleared, animation 0 (the facing kept), state
 * 2. Its caller ($01244A) reads no register or flag it leaves.
 */
void sor2_kind36_stand(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x10u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x20u));
    sor2_w16(self + OBJ_MOVE_CE, 0u);
    sor2_w16(self + OBJ_COUNT_D0, 0u);
    sor2_w8(self + OBJ_C3, 0u);
    sor2_w8(self + OBJ_C4, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
    sor2_w16(self + OBJ_STATE, 0x0002u);
}
