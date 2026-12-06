/*
 * Player state handlers (M2.2b) that the state dispatchers $00B44E and
 * $00B4CC call through their state tables (JSR (A0)) with the player in
 * A2, the other player in A1 (the dispatchers' callers set it) and the
 * buttons in D7.W. The dispatchers go on to $001B3C and code that loads
 * every register it reads, so the handlers return nothing.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_KIND = 0x0Cu,       /* word: the character, 0-6 in twos */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_1E = 0x1Eu,         /* byte; bit 0: an animation ended */
    OBJ_SPEED_Y = 0x2Eu,    /* long */
    OBJ_3A = 0x3Au,         /* word: the prompt's blink count */
    OBJ_SPEED_X = 0x40u,    /* long; the word is added to */
    OBJ_SPEED_DEPTH = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,   /* byte */
    OBJ_FLAGS_49 = 0x49u,   /* byte */
    OBJ_4A = 0x4Au,         /* byte: frames to wait */
    OBJ_50 = 0x50u,         /* word */
    OBJ_OFFSET_X = 0x5Au,   /* long */
    OBJ_HEIGHT = 0x5Eu,     /* long; its high word the height */
    OBJ_6C = 0x6Cu,         /* word */
    OBJ_VDP_CMD = 0x74u,    /* long: the HUD panel's VDP write command */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_LIVES = 0x82u,      /* word: below 0, out of the game */
    OBJ_CONTINUES = 0xA4u,  /* word */
    OBJ_HELD_BY = 0x8Au,    /* long: the hitter */
    OBJ_DAMAGE = 0x8Eu,     /* word */
    OBJ_92 = 0x92u,         /* word: the knock-back speed */
    OBJ_BAR_HEALTH = 0xA8u, /* word */
    STATE_LIMIT = 0x36u,    /* states from here: the other player not in play */
    VDP_DATA = 0x00C00000u,
    PROMPT_TEXT = 0x00B5C0u, /* "PRESS START" */
    BLANK_TEXT = 0x00B5D0u,  /* spaces */
    OTHER_MODE = 0xFFFFFC6Du, /* byte: no start prompt */
    GAME_MODE = 0xFFFFFC18u,  /* word: 2, the duel */
    TIMER_BCD = 0xFFFFFC3Cu,  /* word */
    TIMER_FRAMES = 0xFFFFFC3Eu, /* byte */
    SHAKE = 0xFFFFFC4Cu,      /* byte */
    PLAYER2 = 0xFFFFF000u,
    ENTERING = 0xFFFFFC4Du,   /* byte: $FF while a player enters again */
    KO_SOUNDS = 0x00BC78u,    /* word table by kind: the knock-out cry */
};

static void set_bit8(uint32_t addr, uint8_t bit) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bit)); }
static void clear_bit8(uint32_t addr, uint8_t bit) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bit)); }

static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/* The VDP write command `cmd` (a long to the control port), then the text
 * at `text` ($001AFC, which the original jumps to or calls). */
static void text_at(uint32_t cmd, uint32_t text) {
    sor2_vdp_ctrl32(cmd);
    sor2_draw_text(text, VDP_DATA);
}

/*
 * @inside $00B776 (no @routine tag: its one caller is $00B558, and the
 * join script calls it once, below the join capture's spacing of 20, so
 * no replay can stop at it; checked through $00B558's sweeps and mutants)
 *
 * The player `self` (A2) joins: health +$80 = 0, +$A8 = 0, state $34.
 * When the other player `other` (A1) is in play (its state below $36,
 * unsigned) with the same kind +$0C, self takes the next kind (+2; 8
 * wraps to 0; once, even when that one is taken too). Then the blank text
 * at +$74 - $00020000 and at $00FC0000 below that. Its one caller
 * ($00B588 in $00B558) reads no register it leaves.
 */
void sor2_player_join(uint32_t self, uint32_t other) {
    sor2_w16(self + OBJ_HEALTH, 0u);
    sor2_w16(self + OBJ_BAR_HEALTH, 0u);
    sor2_w16(self + OBJ_STATE, 0x34u);
    if (sor2_r16(other + OBJ_STATE) < STATE_LIMIT && sor2_r16(other + OBJ_KIND) == sor2_r16(self + OBJ_KIND)) {
        sor2_w16(self + OBJ_KIND, (uint16_t)(sor2_r16(self + OBJ_KIND) + 2u));
        if (sor2_r16(self + OBJ_KIND) == 8u) sor2_w16(self + OBJ_KIND, 0u);
    }
    const uint32_t cmd = sor2_r32(self + OBJ_VDP_CMD) - 0x00020000u;
    text_at(cmd, BLANK_TEXT);
    text_at(cmd + 0x00FC0000u, BLANK_TEXT);
}

/*
 * @routine $00B558
 *
 * The player `self` (A2) out of the game, waiting for start: the text
 * goes to its panel at +$74 + $007E0000. With $FFFC6D set, blank text.
 * With start (bit 7 of the buttons D7) it joins (state $34, $00B776 with
 * the other player `other`, A1), then blank text. Otherwise its blink
 * count +$3A counts up, and the prompt shows while bits 4-5 of it are
 * not both clear, else blank text.
 */
void sor2_player_wait_start(uint32_t self, uint32_t other, uint16_t buttons) {
    uint32_t text = BLANK_TEXT;
    if (sor2_r8(OTHER_MODE) == 0u) {
        if ((buttons & 0x80u) != 0u) {
            sor2_w16(self + OBJ_STATE, 0x34u);
            sor2_player_join(self, other);
        } else {
            const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_3A) + 1u);
            sor2_w16(self + OBJ_3A, count);
            if ((count & 0x30u) != 0u) text = PROMPT_TEXT;
        }
    }
    text_at(sor2_r32(self + OBJ_VDP_CMD) + 0x007E0000u, text);
}

/*
 * @routine $00BC80
 *
 * The player `self` (A2) as the stage timer runs out (the timer $FFFC3C
 * reset to $9900, $FFFC3E = 0, drawn by $001CA6). Unless bit 2 of +$48
 * is set (landed): it falls (height +$5E += Y speed +$2E; the speed +=
 * $4000), and once the new speed and the height are both not negative
 * (signed longs) it lands: bit 2 of +$48 set, sound $0422, +$44 and
 * +$5E cleared, animation | $1E. Then, with bit 0 of +$1E (the
 * animation ended), it stands: animation keeps its facing bit, state 2,
 * bit 2 of +$48 cleared, bit 7 of +$49 set, +$50 = $78.
 */
void sor2_player_timer_out(uint32_t self) {
    sor2_w16(TIMER_BCD, 0x9900u);
    sor2_w8(TIMER_FRAMES, 0u);
    sor2_draw_timer();
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) == 0u) {
        sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Y));
        const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00004000u;
        sor2_w32(self + OBJ_SPEED_Y, speed);
        if ((int32_t)speed < 0 || (int32_t)sor2_r32(self + OBJ_HEIGHT) < 0) return;
        set_bit8(self + OBJ_FLAGS_48, 0x04u);
        sor2_sound_request(0x0422u);
        sor2_w32(self + OBJ_SPEED_DEPTH, 0u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        set_anim(self, 0x1Eu);
    }
    if ((sor2_r8(self + OBJ_1E) & 0x01u) == 0u) return;
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    clear_bit8(self + OBJ_FLAGS_48, 0x04u);
    set_bit8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_50, 0x78u);
}

/* X speed's word += or -= the knock-back +$92, away from where self faces. */
static void knock_back(uint32_t self) {
    const uint16_t d = sor2_r16(self + OBJ_92);
    const uint16_t x = sor2_r16(self + OBJ_SPEED_X);
    sor2_w16(self + OBJ_SPEED_X, (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u ? (uint16_t)(x - d) : (uint16_t)(x + d));
}

/* Height += Y speed, speed += $4000; true when the new speed or the
 * height word is negative. */
static bool fall(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Y));
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00004000u;
    sor2_w32(self + OBJ_SPEED_Y, speed);
    if ((int32_t)speed < 0) return true;
    return (int16_t)sor2_r16(self + OBJ_HEIGHT) < 0;
}

/* $00C424: up again: animation keeps its facing bit, state 2, +$49 bit 4
 * cleared and 7 set, +$48 bits 2 and 3 cleared, height 0, +$50 = $3C
 * ($1E in the duel). */
static void get_up(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    clear_bit8(self + OBJ_FLAGS_49, 0x10u);
    set_bit8(self + OBJ_FLAGS_49, 0x80u);
    clear_bit8(self + OBJ_FLAGS_48, 0x04u);
    clear_bit8(self + OBJ_FLAGS_48, 0x08u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_50, sor2_r16(GAME_MODE) == 2u ? 0x1Eu : 0x3Cu);
}

/*
 * @routine $00C2B6
 *
 * The player `self` (A2) knocked down, with its buttons `buttons` (D7.W).
 * +$5A cleared; while +$4A is set it counts down and nothing else. By the
 * bits of +$48:
 *  - bit 3 (down) without bit 2: at the end of the animation (+$1E bit
 *    0) it gets up ($00C424);
 *  - bit 2 (bouncing): with the height +$5E negative it moves back and
 *    falls, returning while the new Y speed or the height word is
 *    negative; then height 0 and, at the end of the animation, animation
 *    | $18, bit 2 cleared and bit 3 set;
 *  - neither (flying): it moves back and falls; while the speed or the
 *    height word is negative it returns, after the thrown hit test
 *    ($00513A, jumped to) when bit 7 of +$48 is set. On the ground, +$49
 *    bit 4 cleared; bit 7 of +$48 (thrown) clear: the bounce below.
 *    Thrown (bit 7 cleared) with bit 6 set (cleared), down (bit 8) and
 *    bit 13 of the buttons: a break fall (sound $0422, $00C424). Else the
 *    landing hurts: $FFFC4C = $1F, sound $0426, health +$80 -= the damage
 *    +$8E (a quarter when not the duel and the hitter +$8A is at most
 *    $FFF000, unsigned), and at 0 or below (unsigned) +$49 = 0 and state
 *    6. The bounce: animation | $16, +$49 bit 3 set, +$6C = $1509, +$92
 *    halved (signed), +$48 bit 2 set, +$44 = 0, height $FFFFFFFF, Y speed
 *    $FFFE4000.
 */
void sor2_player_knocked_down(uint32_t self, uint16_t buttons) {
    sor2_w32(self + OBJ_OFFSET_X, 0u);
    const uint8_t wait = sor2_r8(self + OBJ_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_4A, (uint8_t)(wait - 1u));
        return;
    }
    const uint8_t f48 = sor2_r8(self + OBJ_FLAGS_48);
    if ((f48 & 0x04u) != 0u) {
        if ((int16_t)sor2_r16(self + OBJ_HEIGHT) < 0) {
            knock_back(self);
            if (fall(self)) return;
        }
        sor2_w32(self + OBJ_HEIGHT, 0u);
        if ((sor2_r8(self + OBJ_1E) & 0x01u) == 0u) return;
        set_anim(self, 0x18u);
        clear_bit8(self + OBJ_FLAGS_48, 0x04u);
        set_bit8(self + OBJ_FLAGS_48, 0x08u);
        return;
    }
    if ((f48 & 0x08u) != 0u) {
        if ((sor2_r8(self + OBJ_1E) & 0x01u) != 0u) get_up(self);
        return;
    }
    knock_back(self);
    if (fall(self)) {
        if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) sor2_thrown_hit(self);
        return;
    }
    clear_bit8(self + OBJ_FLAGS_49, 0x10u);
    const uint8_t thrown = sor2_r8(self + OBJ_FLAGS_48);
    clear_bit8(self + OBJ_FLAGS_48, 0x80u);
    if ((thrown & 0x80u) != 0u) {
        clear_bit8(self + OBJ_FLAGS_48, 0x40u);
        if ((thrown & 0x40u) != 0u && (buttons & 0x0100u) != 0u && (buttons & 0x2000u) != 0u) {
            sor2_sound_request(0x0422u);
            get_up(self);
            return;
        }
        sor2_w8(SHAKE, 0x1Fu);
        sor2_sound_request(0x0426u);
        uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
        if (sor2_r16(GAME_MODE) != 2u && sor2_r32(self + OBJ_HELD_BY) <= PLAYER2) damage = (uint16_t)(damage >> 2);
        const uint16_t health = sor2_r16(self + OBJ_HEALTH);
        sor2_w16(self + OBJ_HEALTH, (uint16_t)(health - damage));
        if (health <= damage) {
            sor2_w8(self + OBJ_FLAGS_49, 0u);
            sor2_w16(self + OBJ_STATE, 6u);
        }
    }
    set_anim(self, 0x16u);
    set_bit8(self + OBJ_FLAGS_49, 0x08u);
    sor2_w16(self + OBJ_6C, 0x1509u);
    sor2_w16(self + OBJ_92, (uint16_t)((int16_t)sor2_r16(self + OBJ_92) >> 1));
    set_bit8(self + OBJ_FLAGS_48, 0x04u);
    sor2_w32(self + OBJ_SPEED_DEPTH, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0xFFFFFFFFu);
    sor2_w32(self + OBJ_SPEED_Y, 0xFFFE4000u);
}

/*
 * @routine $00BBA0
 *
 * The player `self` (A2) knocked out (state 6, health gone). While +$4A
 * is set it counts down and nothing else. Without bit 2 of +$48 (the
 * first fall): it moves back and falls, returning while the new Y speed
 * or the height is negative; then the bounce: animation | $16, +$49 bit 3
 * set, +$6C = $1509, +$92 halved (signed), +$48 bit 2 set, +$44 = 0,
 * height $FFFFFFFF, Y speed $FFFE4000. With bit 2 (bouncing): while the
 * height is negative it moves back and falls, returning as above; then
 * it lies down: +$49 = 0, the count +$3A = $3C, state 8, and the kind's
 * sound from the word table at $00BC78 by +$0C.
 */
void sor2_player_knocked_out(uint32_t self) {
    const uint8_t wait = sor2_r8(self + OBJ_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_4A, (uint8_t)(wait - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) == 0u) {
        knock_back(self);
        if (fall(self)) return;
        set_bit8(self + OBJ_FLAGS_49, 0x08u);
        sor2_w16(self + OBJ_6C, 0x1509u);
        sor2_w16(self + OBJ_92, (uint16_t)((int16_t)sor2_r16(self + OBJ_92) >> 1));
        set_bit8(self + OBJ_FLAGS_48, 0x04u);
        sor2_w32(self + OBJ_SPEED_DEPTH, 0u);
        sor2_w32(self + OBJ_HEIGHT, 0xFFFFFFFFu);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFE4000u);
        set_anim(self, 0x16u);
        return;
    }
    if ((int32_t)sor2_r32(self + OBJ_HEIGHT) < 0) {
        knock_back(self);
        if (fall(self)) return;
    }
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w16(self + OBJ_3A, 0x3Cu);
    sor2_w16(self + OBJ_STATE, 8u);
    const uint32_t kind = (uint32_t)(int32_t)(int16_t)sor2_r16(self + OBJ_KIND);
    sor2_sound_request(sor2_be16(sor2_data(KO_SOUNDS + kind, 2u)));
}

/*
 * @routine $00BB62
 *
 * The player `self` (A2) lying knocked out (state 8). Nothing in the duel
 * ($FFFC18 = 2). The count +$3A counts down; until 0, bit 4 of +$1E
 * follows bit 1 of the count's low byte (it blinks). At 0 a life is used
 * (+$82 down by 1): with lives left (not below 0) $FFFC4D = $FF and it
 * enters again ($007E9C); with none, its continues +$A4 down by 1 and the
 * game over ($00B988). Its callers read no register it leaves.
 */
void sor2_player_down_out(uint32_t self) {
    if (sor2_r16(GAME_MODE) == 2u) return;
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_3A) - 1u);
    sor2_w16(self + OBJ_3A, count);
    if (count != 0u) {
        if ((sor2_r8(self + OBJ_3A + 1u) & 0x02u) != 0u) set_bit8(self + OBJ_1E, 0x10u);
        else clear_bit8(self + OBJ_1E, 0x10u);
        return;
    }
    const uint16_t lives = (uint16_t)(sor2_r16(self + OBJ_LIVES) - 1u);
    sor2_w16(self + OBJ_LIVES, lives);
    if ((int16_t)lives >= 0) {
        sor2_w8(ENTERING, 0xFFu);
        sor2_player_enter(self);
        return;
    }
    sor2_w16(self + OBJ_CONTINUES, (uint16_t)(sor2_r16(self + OBJ_CONTINUES) - 1u));
    sor2_game_over(self);
}
