/*
 * Kind $18 enemies (state table $016B6A, Stage 5 on): the hop (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_16 = 0x16u,       /* word */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_ANIM_DONE = 0x1Eu, /* byte; bit 0: the animation has ended */
    OBJ_SPEED_2A = 0x2Au, /* long: the hop's X speed */
    OBJ_RISE = 0x2Eu,     /* long: the hop's height speed */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_HEIGHT = 0x5Eu,   /* long: the height (negative: in the air) */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word */
    SHAKE = 0xFFFFFC4Cu,  /* byte */
    GRAVITY = 0x5000u,
    SOUND_LAND = 0x0426u,
};

static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/* `bits` animation, state `state`, +$CE and +$D0 cleared ($0173C0 with
 * animation 0 and state 2, or $01742E). */
static void next_state(uint32_t self, uint16_t bits, uint16_t state) {
    set_anim(self, bits);
    sor2_w16(self + OBJ_STATE, state);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
}

/*
 * $01740E, the choice after the hop (shared with $0173DC, which jumps
 * there): with a strict target ($00F342) within 7 in depth and more than
 * $10 but at most $46 away in X, animation $3A and state $1C; otherwise
 * animation 0 and state 2 ($0173C0).
 */
static void after_hop(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (t.found && t.dy <= 7u && t.dx <= 0x46u && t.dx > 0x10u) {
        next_state(self, 0x3Au, 0x1Cu);
    } else {
        next_state(self, 0u, 2u);
    }
}

/*
 * @routine $0174BA
 *
 * Kind $18's hop: a hit ($00541A) or a hold ($00552C) takes over. When
 * the animation has ended (bit 0 of +$1E), the choice after it
 * ($01740E). On frame 2 it moves: +$40 = +$2A, the height +$5E += the
 * rise +$2E, then +$2E += $5000; when the height is no longer negative
 * it lands: +$5E, +$40, +$2A and +$2E cleared, +$16 = 1, $FFFC4C = $1F
 * and sound $0426. The pass reads no register it leaves.
 */
void sor2_kind18_hop(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_ANIM_DONE) & 1u) != 0u) {
        after_hop(self);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    const uint32_t rise = sor2_r32(self + OBJ_RISE);
    sor2_w32(self + OBJ_RISE, rise + GRAVITY);
    const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + rise;
    sor2_w32(self + OBJ_HEIGHT, height);
    if ((height & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_2A, 0u);
    sor2_w32(self + OBJ_RISE, 0u);
    sor2_w16(self + OBJ_16, 1u);
    sor2_w8(SHAKE, 0x1Fu);
    sor2_sound_request(SOUND_LAND);
}
