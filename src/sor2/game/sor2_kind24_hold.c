/*
 * Enemy kind $24 (M2.2c): a handler that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $011DB0.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS_49 = 0x49u,  /* bit 4: held; bit 5: holding */
    OBJ_HELD = 0x86u,      /* long: the object it holds */
    OBJ_C3 = 0xC3u,        /* byte */
    OBJ_C4 = 0xC4u,        /* byte */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    LEVEL = 0xFFFFFC6Au,   /* word: the difficulty */
    SOUND_HOLD = 0x022Fu,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $01236A
 *
 * States $1A and $1C of kind $24 (table $011DB0), holding a player. The
 * hit reaction first ($00541A; taken: nothing more). While self holds
 * (bit 5 of +$49) and the object +$86 is held (bit 4 of its +$49), +$D0
 * counts down; at 0 it starts again at ($FFFC6A >> 2) + 2, with state
 * $2E, animation $30 and sound $022F. Otherwise it lets go: bits 4 and 5
 * of +$49, +$CE, +$D0, +$C3 and +$C4 cleared, animation 0, state 2. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind24_hold(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) != 0u && (sor2_r8(held + OBJ_FLAGS_49) & 0x10u) != 0u) {
        const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
        sor2_w16(self + OBJ_MOVE_D0, left);
        if (left != 0u) return;
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)((sor2_r16(LEVEL) >> 2) + 2u));
        sor2_w16(self + OBJ_STATE, 0x2Eu);
        set_anim(self, 0x30u);
        sor2_sound_request(SOUND_HOLD);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x30u));
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w8(self + OBJ_C3, 0u);
    sor2_w8(self + OBJ_C4, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}
