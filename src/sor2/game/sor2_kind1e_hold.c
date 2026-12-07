/*
 * Kind $1E enemies (state table $01907E, Stage 6 on): holding a player
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FLAGS_49 = 0x49u, /* byte; bit 4: held, bit 5: holding */
    OBJ_HELD = 0x86u,     /* long: the object held */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_COUNT = 0xD0u,    /* word: frames left in the hold */
    OBJ_DF = 0xDFu,       /* byte: the hold's length, times 4 */
};

static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/*
 * @routine $0197F6
 *
 * Kind $1E holding: a hit ($00541A) takes over. While it holds (bit 5 of
 * +$49) an object +$86 that is held (bit 4 of its +$49), +$D0 counts
 * down; at 0 it restarts at +$DF / 4 + 1 with animation $30 (facing
 * kept) and state $16. When the hold is broken: bits 4 and 5 of +$49
 * cleared, +$CE and +$D0 cleared, animation 0 and state 2. The pass
 * reads no register it leaves.
 */
void sor2_kind1e_holding(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) != 0u && (sor2_r8(held + OBJ_FLAGS_49) & 0x10u) != 0u) {
        const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
        sor2_w16(self + OBJ_COUNT, count);
        if (count != 0u) return;
        sor2_w16(self + OBJ_COUNT, (uint16_t)((sor2_r8(self + OBJ_DF) >> 2) + 1u));
        set_anim(self, 0x30u);
        sor2_w16(self + OBJ_STATE, 0x16u);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x30u));
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}
