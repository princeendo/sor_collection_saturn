/*
 * Enemy kind $32 (M2.2c): a handler that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $01F626.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS_49 = 0x49u,  /* bit 4: held; bit 5: holding; bit 7 */
    OBJ_HELD = 0x86u,      /* long: the object it holds */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $01FCBC
 *
 * State $1A of kind $32 (table $01F626), holding a player. The hit
 * reaction first ($00541A; taken: nothing more). While self holds (bit 5
 * of +$49) and the object +$86 is held (bit 4 of its +$49), +$D0 counts
 * down; at 0, +$D0 = 3, animation $3A and state $2A. Otherwise it lets
 * go ($01FDCE): bit 7 of +$49 set, bits 4 and 5 cleared, +$CE and +$D0
 * cleared, animation 0, state 2. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind32_hold(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) != 0u && (sor2_r8(held + OBJ_FLAGS_49) & 0x10u) != 0u) {
        const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
        sor2_w16(self + OBJ_MOVE_D0, left);
        if (left != 0u) return;
        sor2_w16(self + OBJ_MOVE_D0, 3u);
        set_anim(self, 0x3Au);
        sor2_w16(self + OBJ_STATE, 0x2Au);
        return;
    }
    const uint8_t f = sor2_r8(self + OBJ_FLAGS_49);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((f | 0x80u) & ~0x30u));
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}
