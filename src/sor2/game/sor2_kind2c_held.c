/*
 * SoR2 native game logic: enemy kind $2C (table $01D58E; M2.2c, Stage 7
 * on) going off, and held by a player from the front or behind.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_END = 0x1Eu,  /* byte */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte: bit 7, just taken hold of */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 4 held; bit 5 holding (the holder's) */
    OBJ_HIT_4A = 0x4Au,    /* byte */
    OBJ_TIMER_50 = 0x50u,  /* word */
    OBJ_LIFE = 0x80u,      /* word */
    OBJ_LIVES = 0x82u,     /* word */
    OBJ_HELD_BY = 0x8Au,   /* long: the holder */
    OBJ_GRIP = 0xC8u,      /* byte: the holder's moves it takes before it breaks free */
    OBJ_STEP = 0xCEu,      /* word */
    OBJ_WAIT = 0xD0u,      /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte: bit 1 gone off once, bit 2 a boss */
    OBJ_BLOWS = 0xDFu,     /* byte */
    FRONT_ANIMS = 0x01E44Au, /* words by the holder's kind */
    BEHIND_ANIMS = 0x01E4A0u,
    STATE_FREE = 0x02u,
    STATE_HELD_FRONT = 0x10u,
    STATE_HELD_BEHIND = 0x12u,
    STATE_BROKE_FREE = 0x22u,
    HOLDER_KNEE = 0x1Au,   /* the holder's states that cost a grip */
    HOLDER_THROW = 0x1Cu,
    ANIM_BROKE_FREE = 0x38u,
    PARTS_STATE = 0x08u,
    PARTS_D3 = 0x03u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

static uint16_t table16(uint32_t table, uint16_t offset) {
    return sor2_be16(sor2_data(table + (uint32_t)(int32_t)(int16_t)offset, 2u));
}

/* +$C8 less 1: true when it goes negative. */
static bool grip_lost(uint32_t self) {
    const uint8_t grip = (uint8_t)(sor2_r8(self + OBJ_GRIP) - 1u);
    sor2_w8(self + OBJ_GRIP, grip);
    return (grip & 0x80u) != 0u;
}

/*
 * @routine $01DD7E
 *
 * Kind $2C goes off: its life +$80 cleared; the first time (bit 1 of +$DE
 * set now), a boss (bit 2 of +$DE) brings the other enemies down
 * ($00E752). It leaves play (state, +$1E, +$49 cleared) and goes off at
 * its shadow ($018C54: state 8, +$D2 3). The dispatcher and $01E4F4's
 * branch read no register it leaves.
 */
void sor2_kind2c_go_off_state(uint32_t self) {
    sor2_w16(self + OBJ_LIFE, 0u);
    const uint8_t de = sor2_r8(self + OBJ_FLAGS_DE);
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(de | 0x02u));
    if ((de & 0x02u) == 0u && (de & 0x04u) != 0u) sor2_enemies_fall(self);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_ANIM_END, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_spawn_parts(self, sor2_r32(self + OBJ_SHADOW_X), sor2_r32(self + OBJ_SHADOW_Y), PARTS_STATE, PARTS_D3);
}

/*
 * @inside $01E4D6, the ending of $01E476 that $01E3F8 shares: the grip
 * is gone. Bit 4 of +$49 and the holder's bit 5 of +$49 cleared; with no
 * bar left (+$82) and the life at most $10 it goes off ($01DD7E), else
 * +$50 = $14, animation $38, state $22.
 */
static void broke_free(uint32_t self) {
    const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x10u));
    sor2_w8(holder + OBJ_FLAGS_49, (uint8_t)(sor2_r8(holder + OBJ_FLAGS_49) & ~0x20u));
    if (sor2_r16(self + OBJ_LIVES) == 0u && sor2_r16(self + OBJ_LIFE) <= 0x10u) {
        sor2_kind2c_go_off_state(self);
        return;
    }
    sor2_w16(self + OBJ_TIMER_50, 0x0014u);
    set_anim(self, ANIM_BROKE_FREE);
    sor2_w16(self + OBJ_STATE, STATE_BROKE_FREE);
}

/*
 * @inside $01E512, the ending of $01E476 that $01E3F8 shares: let go.
 * +$CE and +$D0 cleared, bit 7 of +$49 set and bits 4 and 5 cleared,
 * animation 0, state 2.
 */
static void let_go(uint32_t self) {
    sor2_w16(self + OBJ_STEP, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x30u));
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, STATE_FREE);
}

/*
 * @routine $01E3F8
 *
 * Kind $2C held from the front. Just taken (bit 7 of +$48): state $10,
 * +$4A cleared, and the animation by the holder's (+$8A) kind: $2A for
 * kind 4 from its animation $4E up, $2C for kind 0 from $50 up, else
 * the word at $01E44A + kind. Else, when the holder no longer holds (bit
 * 5 of its +$49 clear) it lets go ($01E512); after the hit reaction
 * ($00541A; taken, nothing more), each frame the holder is in state $1A
 * costs a grip (+$C8); past 0 it breaks free ($01E4D6). The dispatcher
 * reads no register it leaves.
 */
void sor2_kind2c_held_front_state(uint32_t self) {
    const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, STATE_HELD_FRONT);
        sor2_w8(self + OBJ_HIT_4A, 0u);
        const uint16_t kind = sor2_r16(holder + OBJ_KIND);
        uint16_t anim;
        if (kind == 4u && sor2_r16(holder + OBJ_ANIM) >= 0x4Eu) anim = 0x2Au;
        else if (kind == 0u && sor2_r16(holder + OBJ_ANIM) >= 0x50u) anim = 0x2Cu;
        else anim = table16(FRONT_ANIMS, kind);
        set_anim(self, anim);
        return;
    }
    if ((sor2_r8(holder + OBJ_FLAGS_49) & 0x20u) == 0u) {
        let_go(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(holder + OBJ_STATE) == HOLDER_KNEE && grip_lost(self)) broke_free(self);
}

/*
 * @routine $01E476
 *
 * Kind $2C held from behind. Just taken (bit 7 of +$48): state $12, +$4A
 * cleared, the animation the word at $01E4A0 + the holder's kind. Else,
 * as $01E3F8, but a grip goes each frame the holder is in state $1C with
 * +$DF at 3 or more. The dispatcher reads no register it leaves.
 */
void sor2_kind2c_held_behind_state(uint32_t self) {
    const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, STATE_HELD_BEHIND);
        sor2_w8(self + OBJ_HIT_4A, 0u);
        set_anim(self, table16(BEHIND_ANIMS, sor2_r16(holder + OBJ_KIND)));
        return;
    }
    if ((sor2_r8(holder + OBJ_FLAGS_49) & 0x20u) == 0u) {
        let_go(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(holder + OBJ_STATE) == HOLDER_THROW && sor2_r8(self + OBJ_BLOWS) >= 3u && grip_lost(self))
        broke_free(self);
}
