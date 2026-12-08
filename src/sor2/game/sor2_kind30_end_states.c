/*
 * Kind $30 enemies (state table $01E674): state $18, waiting until it
 * is the last pair left ($01EBC0), and state 6, its defeat ($01F37C)
 * (M2.2c, Stage 8).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (the byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,    /* byte */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long; its high word moved here */
    OBJ_MOVE_Y = 0x44u,    /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte; bit 2: bounced */
    OBJ_HIT = 0x49u,       /* byte */
    OBJ_WAIT_4A = 0x4Au,   /* byte */
    OBJ_HEIGHT = 0x5Eu,    /* long; its high word the height */
    OBJ_SPRITE_6C = 0x6Cu, /* word */
    OBJ_LIFE = 0x80u,      /* word */
    OBJ_HITTER_86 = 0x86u, /* long */
    OBJ_HITTER = 0x8Au,    /* long */
    OBJ_FALL_92 = 0x92u,   /* word: the fall's X step */
    OBJ_ANIM_BASE = 0xC4u, /* word: added to the animation */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    STAGE = 0xFFFFFC44u,   /* word */
    SPAWN_OTHER = 0xFFFFFCD6u, /* long: a spawn script's record in the cartridge (its byte 1: the section) */
    SPAWN_NEXT = 0xFFFFFCD2u,
    SCROLL_FC1E = 0xFFFFFC1Eu, /* word */
    END_FLAG = 0xFFFFFC4Au,    /* byte */
    FALL_FLAG = 0xFFFFFCC9u,   /* byte */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

static void add_anim_base(uint32_t self) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + sor2_r16(self + OBJ_ANIM_BASE)));
}

/*
 * @routine $01EBC0
 *
 * Kind $30 state $18. With no player in play ($01ECF8) nothing more.
 * Otherwise animation $32 + +$C4; then, unless the byte +$01 of either
 * spawn record at $FFFCD6 or $FFFCD2 (cartridge records, read through
 * sor2_data) equals the low byte of $FFFC44, with
 * exactly two enemy objects in use ($00E508): on stage $0A ($FFFC44)
 * state $1A, animation $34 + +$C4 and sounds $0232 and $0001; elsewhere,
 * with $FFFC1E = $0100, $FFFC4A = $FF. Always (but after $01ECF8) +$DE
 * bit 4 is set. The dispatcher reads no register it leaves.
 */
void sor2_kind30_wait_last_pair(uint32_t self) {
    if (sor2_kind30_no_players(self)) return;
    set_anim(self, 0x0032u);
    add_anim_base(self);
    const uint8_t stage = (uint8_t)sor2_r16(STAGE);
    if (*sor2_data(sor2_r32(SPAWN_OTHER) + 1u, 1u) != stage && *sor2_data(sor2_r32(SPAWN_NEXT) + 1u, 1u) != stage &&
        (uint8_t)sor2_count_enemies() == 2u) {
        if (sor2_r16(STAGE) == 0x000Au) {
            sor2_w16(self + OBJ_STATE, 0x001Au);
            set_anim(self, 0x0034u);
            add_anim_base(self);
            sor2_sound_request(0x0232u);
            sor2_sound_request(0x0001u);
        } else if (sor2_r16(SCROLL_FC1E) == 0x0100u) {
            sor2_w8(END_FLAG, 0xFFu);
        }
    }
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
}

/* The fall's X step: half +$92 (signed) off the high word of +$40 facing
 * left, onto it facing right. */
static void fall_step_x(uint32_t self) {
    const uint16_t step = (uint16_t)((int16_t)sor2_r16(self + OBJ_FALL_92) >> 1);
    const uint16_t x = sor2_r16(self + OBJ_MOVE_X);
    sor2_w16(self + OBJ_MOVE_X, (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u ? (uint16_t)(x - step) : (uint16_t)(x + step));
}

/* The height +$5E gains the speed +$2E, which gains $2000; true when the
 * new speed is negative (still rising). */
static bool fall_step_z(uint32_t self) {
    const uint32_t v = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + v);
    const uint32_t nv = v + 0x00002000u;
    sor2_w32(self + OBJ_SPEED_Z, nv);
    return (nv & 0x80000000u) != 0u;
}

static bool height_negative(uint32_t self) { return (sor2_r16(self + OBJ_HEIGHT) & 0x8000u) != 0u; }

/*
 * @routine $01F37C
 *
 * Kind $30 state 6, its defeat: the health +$80 cleared and a frame wait
 * ($001A5E with 0). The first time (+$DE bit 1, set here) sounds $020B
 * and $0001, $FFFCC9 = $FF and the other enemies fall ($00E752). While
 * +$4A is nonzero it counts down and nothing more. Before the bounce
 * (+$48 bit 2): the X step, the height step, and while rising or above
 * the floor the spark ($01F544); on the floor the cry ($00EADE), +$49
 * bit 3, +$6C = $1509, +$92 halved (signed), the bounce bit, +$44 = 0,
 * height $FFFFFFFF, Z speed $FFFF4000 and animation $16. After it: in the
 * air the X and height steps (rising: nothing more); on the floor the
 * defeat scores ($00EF62), +$86, +$8A and +$49 cleared, state 8 and
 * animation $1A. The dispatcher reads no register it leaves.
 */
void sor2_kind30_defeated_fall(uint32_t self) {
    sor2_w16(self + OBJ_LIFE, 0u);
    sor2_wait_frames_bare(0u);
    const uint8_t de = sor2_r8(self + OBJ_FLAGS_DE);
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(de | 0x02u));
    if ((de & 0x02u) == 0u) {
        sor2_sound_request(0x020Bu);
        sor2_sound_request(0x0001u);
        sor2_w8(FALL_FLAG, 0xFFu);
        sor2_enemies_fall(self);
    }
    const uint8_t wait = sor2_r8(self + OBJ_WAIT_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT_4A, (uint8_t)(wait - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) == 0u) {
        fall_step_x(self);
        if (fall_step_z(self) || height_negative(self)) {
            sor2_kind30_spark(self);
            return;
        }
        sor2_enemy_cry(self);
        sor2_w8(self + OBJ_HIT, (uint8_t)(sor2_r8(self + OBJ_HIT) | 0x08u));
        sor2_w16(self + OBJ_SPRITE_6C, 0x1509u);
        sor2_w16(self + OBJ_FALL_92, (uint16_t)((int16_t)sor2_r16(self + OBJ_FALL_92) >> 1));
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) | 0x04u));
        sor2_w32(self + OBJ_MOVE_Y, 0u);
        sor2_w32(self + OBJ_HEIGHT, 0xFFFFFFFFu);
        sor2_w32(self + OBJ_SPEED_Z, 0xFFFF4000u);
        set_anim(self, 0x0016u);
        return;
    }
    if (height_negative(self)) {
        fall_step_x(self);
        if (fall_step_z(self)) return;
        if (height_negative(self)) return;
    }
    sor2_enemy_defeat_score(self);
    sor2_w32(self + OBJ_HITTER_86, 0u);
    sor2_w32(self + OBJ_HITTER, 0u);
    sor2_w8(self + OBJ_HIT, 0u);
    sor2_w16(self + OBJ_STATE, 0x0008u);
    set_anim(self, 0x001Au);
}
