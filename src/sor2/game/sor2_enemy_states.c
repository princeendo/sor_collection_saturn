/*
 * Enemy state handlers (M2.2b) in $00E000-$00FFFF that the enemy
 * dispatcher's tail $00DD9E calls through its per-kind state tables
 * (JSR (A0)) with the enemy in A2. The handler for the attack state
 * ($00F03A) also reads the dispatcher's D3.B (`d3`), which it passes to
 * the hit test. The dispatcher reads no register or flag a handler
 * leaves.
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_KIND = 0x0Cu,       /* word: the kind, an even table index */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown; 4: hidden */
    OBJ_X = 0x20u,          /* word */
    OBJ_Y = 0x24u,          /* word */
    OBJ_SPEED_Y = 0x2Eu,    /* long: the height's speed */
    OBJ_3A = 0x3Au,         /* word: a countdown */
    OBJ_3B = 0x3Bu,         /* its low byte; bit 1 blinks */
    OBJ_SPEED_X = 0x40u,    /* word, added to */
    OBJ_SPEED_DEPTH = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,   /* bit 2 bouncing, 3 down, 7 thrown */
    OBJ_FLAGS_49 = 0x49u,   /* bit 3, 4 held, 5 holding, 7 in play */
    OBJ_FREEZE = 0x4Au,     /* byte: frames to wait */
    OBJ_KOS = 0x4Cu,        /* word: a player's K.O.s since the last join or continue */
    OBJ_KOS_ALL = 0x4Eu,    /* word: the same since the character select */
    OBJ_50 = 0x50u,         /* word */
    OBJ_HEIGHT = 0x5Eu,     /* long; its high word the height */
    OBJ_6C = 0x6Cu,         /* word */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_LIVES = 0x82u,      /* word */
    OBJ_HOLDING = 0x86u,    /* long */
    OBJ_HELD_BY = 0x8Au,    /* long: the hitter or holder */
    OBJ_DAMAGE = 0x8Eu,     /* word */
    OBJ_90 = 0x90u,         /* word */
    OBJ_92 = 0x92u,         /* word: the knock-back speed */
    OBJ_POINTS = 0x99u,     /* the points a defeat gives */
    OBJ_CE = 0xCEu,         /* word */
    OBJ_D0 = 0xD0u,         /* word */
    OBJ_DE = 0xDEu,         /* byte: bit 1 seen dying, 2 a boss, 3, 4, 5 */
    KIND_BOSS_32 = 0x32u,
    ENEMIES = 0xFFFFF100u,  /* six objects, $100 apart */
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    SCROLL_X = 0xFFFFFC22u, /* word */
    SCROLL_Y = 0xFFFFFC26u, /* word */
    SECTION = 0xFFFFFC44u,  /* word; its low byte against the scripts' */
    SCRIPT_A = 0xFFFFFCD2u, /* long: the next enemy script record ($18 bytes) */
    SCRIPT_B = 0xFFFFFCD6u,
    SECTION_CLEAR = 0xFFFFFC4Au, /* byte */
    NO_INPUT = 0xFFFFFCC9u,      /* byte */
    HELD_ANIMS = 0x00EC06u,   /* words by the holder's kind: thrown facing it */
    BEHIND_ANIMS = 0x00EC82u, /* words by the holder's kind: thrown from behind */
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static bool bit8(uint32_t addr, uint8_t bits) { return (sor2_r8(addr) & bits) != 0u; }
static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}
static bool last_frame(uint32_t self) { return bit8(self + OBJ_FLAGS_1E, 0x01u); }
static bool is_boss(uint32_t self) { return bit8(self + OBJ_DE, 0x04u); }

/* X speed's word += or -= the knock-back +$92, away from where self faces. */
static void knock_back(uint32_t self) {
    const uint16_t d = sor2_r16(self + OBJ_92);
    const uint16_t x = sor2_r16(self + OBJ_SPEED_X);
    sor2_w16(self + OBJ_SPEED_X, bit8(self + OBJ_FACING, 0x01u) ? (uint16_t)(x - d) : (uint16_t)(x + d));
}

/* Height += Y speed, speed += $4000; true when the new speed or the
 * height word is negative (still in the air). */
static bool fall(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Y));
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00004000u;
    sor2_w32(self + OBJ_SPEED_Y, speed);
    if ((int32_t)speed < 0) return true;
    return (int16_t)sor2_r16(self + OBJ_HEIGHT) < 0;
}

/* The bounce on landing ($00E868, $00EA08): +$49 bit 3, +$6C = $1509,
 * +$92 halved (signed), +$48 bit 2 (bouncing), depth speed 0, height
 * $FFFFFFFF, Y speed $FFFE4000, animation | $16. */
static void bounce(uint32_t self) {
    or8(self + OBJ_FLAGS_49, 0x08u);
    sor2_w16(self + OBJ_6C, 0x1509u);
    sor2_w16(self + OBJ_92, (uint16_t)((int16_t)sor2_r16(self + OBJ_92) >> 1));
    or8(self + OBJ_FLAGS_48, 0x04u);
    sor2_w32(self + OBJ_SPEED_DEPTH, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0xFFFFFFFFu);
    sor2_w32(self + OBJ_SPEED_Y, 0xFFFE4000u);
    set_anim(self, 0x16u);
}

/*
 * @routine $00EF62
 *
 * The defeat of `self` (A2) scores for its hitter +$8A when that is a
 * player ($FFEF00 or $FFF000): the points at self + $99 ($001BB8), and
 * the player's counts +$4C and +$4E go up by 1. Its callers ($00E8D4,
 * $01F476) read no register it leaves (A1 = self + $99).
 */
void sor2_enemy_defeat_score(uint32_t self) {
    const uint32_t hitter = sor2_r32(self + OBJ_HELD_BY);
    if (hitter != PLAYER1 && hitter != PLAYER2) return;
    sor2_add_score(hitter, self + OBJ_POINTS);
    sor2_w16(hitter + OBJ_KOS, (uint16_t)(sor2_r16(hitter + OBJ_KOS) + 1u));
    sor2_w16(hitter + OBJ_KOS_ALL, (uint16_t)(sor2_r16(hitter + OBJ_KOS_ALL) + 1u));
}

/* Step a script pointer at `ptr` past the records ($18 bytes) whose
 * second byte is at most `section` (unsigned bytes). */
static void skip_scripts(uint32_t ptr, uint8_t section) {
    uint32_t rec = sor2_r32(ptr);
    while (section >= *sor2_data(rec + 1u, 1u)) rec += 0x18u;
    sor2_w32(ptr, rec);
}

/*
 * @routine $00E752
 *
 * A boss `self` (A2) falls: every other enemy object at $FFF100 in play
 * (state not 0, 6 or 8) falls too: +$82, +$80 and +$49 cleared, +$92 =
 * 2, Y speed $FFFAC400, animation | $14, state 6, and its linked object
 * knocked off ($011BA2). $011BA2 leaves A0 at the linked object (+$34)
 * when it had one (+$32 bit 0), so the scan goes on from that object +
 * $100, as the original's does, for the count left. Then the two script
 * pointers $FFFCD6 and $FFFCD2 skip the records of sections up to the
 * low byte of $FFFC44. Its caller ($00E7F4) reads no register it leaves.
 */
void sor2_enemies_fall(uint32_t self) {
    uint32_t obj = ENEMIES;
    for (int n = 0; n < 6; n++, obj += 0x100u) {
        if (obj == self) continue;
        const uint16_t state = sor2_r16(obj + OBJ_STATE);
        if (state == 0u || state == 6u || state == 8u) continue;
        sor2_w16(obj + OBJ_LIVES, 0u);
        sor2_w16(obj + OBJ_HEALTH, 0u);
        sor2_w8(obj + OBJ_FLAGS_49, 0u);
        sor2_w16(obj + OBJ_92, 2u);
        sor2_w32(obj + OBJ_SPEED_Y, 0xFFFAC400u);
        set_anim(obj, 0x14u);
        sor2_w16(obj + OBJ_STATE, 6u);
        const bool linked = bit8(obj + 0x32u, 0x01u);
        const uint32_t next = sor2_r32(obj + 0x34u);
        sor2_knock_off_linked(obj);
        if (linked) obj = next;
    }
    const uint8_t section = (uint8_t)sor2_r16(SECTION);
    skip_scripts(SCRIPT_B, section);
    skip_scripts(SCRIPT_A, section);
}

/*
 * @routine $00E7E0
 *
 * State 6: `self` (A2) defeated, falling. Health 0. A boss (kind $32, or
 * +$DE bit 2 after $00E752 brings the others down) sets +$DE bit 5 once,
 * with sound $020B and $FFFCC9 set the first time, then waits a frame
 * ($001A5E). Then: while +$4A is set it counts down. Bouncing (+$48 bit
 * 2): with the height negative it moves back and falls, returning while
 * in the air; landed: the defeat's score ($00EF62), +$86 and +$8A
 * cleared, +$49 = 0, state 8 and +$3A = $3C ($64 for a boss). Flying: it
 * moves back and falls, returning while in the air; landed: its cry
 * ($00EADE) and the bounce.
 */
void sor2_enemy_defeated(uint32_t self) {
    sor2_w16(self + OBJ_HEALTH, 0u);
    const bool kind32 = sor2_r16(self + OBJ_KIND) == KIND_BOSS_32;
    if (kind32 || is_boss(self)) {
        if (!kind32) sor2_enemies_fall(self);
        const bool seen = bit8(self + OBJ_DE, 0x20u);
        or8(self + OBJ_DE, 0x20u);
        if (!seen) {
            sor2_sound_request(0x020Bu);
            sor2_w8(NO_INPUT, 0xFFu);
        }
        sor2_wait_frames_bare(0u);
    }
    const uint8_t wait = sor2_r8(self + OBJ_FREEZE);
    if (wait != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));
        return;
    }
    if (!bit8(self + OBJ_FLAGS_48, 0x04u)) {
        knock_back(self);
        if (fall(self)) return;
        sor2_enemy_cry(self);
        bounce(self);
        return;
    }
    if ((int16_t)sor2_r16(self + OBJ_HEIGHT) < 0) {
        knock_back(self);
        if (fall(self)) return;
    }
    sor2_enemy_defeat_score(self);
    sor2_w32(self + OBJ_HOLDING, 0u);
    sor2_w32(self + OBJ_HELD_BY, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w16(self + OBJ_STATE, 8u);
    sor2_w16(self + OBJ_3A, 0x3Cu);
    if (sor2_r16(self + OBJ_KIND) == KIND_BOSS_32 || is_boss(self)) sor2_w16(self + OBJ_3A, 0x64u);
}

/*
 * @routine $00E692
 *
 * State 8: `self` (A2) blinks out. Health 0; a boss (+$DE bit 2) waits a
 * frame ($001A5E). The first time (+$DE bit 1 set here), not a boss: the
 * sound $0217 for kind $10, else $020A or $020B at random ($00F6B8). +$3A
 * counts down; until 0, +$1E bit 4 (hidden) is set for a boss or when
 * bit 1 of +$3B is set, else cleared. At 0, not a boss: +$00 and +$1E
 * cleared ($FFFCC9 too for kind $32). A boss: +$3A = 1, hidden, and when
 * it is the last enemy ($00E508 = 1) $FFFC4A is set and +$00, +$1E and
 * +$3A cleared.
 */
void sor2_enemy_blink_out(uint32_t self) {
    sor2_w16(self + OBJ_HEALTH, 0u);
    if (is_boss(self)) sor2_wait_frames_bare(0u);
    const bool seen = bit8(self + OBJ_DE, 0x02u);
    or8(self + OBJ_DE, 0x02u);
    if (!seen && !is_boss(self)) {
        uint16_t sound = 0x0217u;
        if (sor2_r16(self + OBJ_KIND) != 0x10u) sound = (uint16_t)((sor2_random() & 1u) + 0x020Au);
        sor2_sound_request(sound);
    }
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_3A) - 1u);
    sor2_w16(self + OBJ_3A, n);
    if (n != 0u) {
        if (is_boss(self) || bit8(self + OBJ_3B, 0x02u)) {
            or8(self + OBJ_FLAGS_1E, 0x10u);
        } else {
            clear8(self + OBJ_FLAGS_1E, 0x10u);
        }
        return;
    }
    if (!is_boss(self)) {
        if (sor2_r16(self + OBJ_KIND) == KIND_BOSS_32) sor2_w8(NO_INPUT, 0u);
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_w8(self + OBJ_FLAGS_1E, 0u);
        return;
    }
    sor2_w16(self + OBJ_3A, 1u);
    or8(self + OBJ_FLAGS_1E, 0x10u);
    if (sor2_count_enemies() != 1u) return;
    sor2_w8(SECTION_CLEAR, 0xFFu);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_1E, 0u);
    sor2_w16(self + OBJ_3A, 0u);
}

/*
 * @routine $00E63E
 *
 * A waiting enemy `self` (A2): hit or held, the reaction ($00541A,
 * $00552C) ends the frame. It wakes (+$CE = 0, +$D0 = $14, state 2) when
 * $FFFC22 + X is below $30 (signed), or when a player is found ($00F234)
 * within $70 in X and Y is at most $FFFC26 + $DA (unsigned); otherwise
 * +$DE bit 4 is set.
 *
 * It returns the D3.B it leaves: `d3`, or what $00F234 leaves when it ran
 * (sor2_target_d3). With +$DE bit 4 set no area move follows, so the
 * enemy pass hands it to the next handler (M2.2c-host, 1p-brawl tick
 * 22139: $FFF300's attack height). What the reactions leave is not
 * modelled (`d3`).
 */
uint8_t sor2_enemy_wait_wake_d3(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return d3;
    if (sor2_hold_reaction(self)) return d3;
    if ((int16_t)(uint16_t)(sor2_r16(SCROLL_X) + sor2_r16(self + OBJ_X)) >= 0x30) {
        const sor2_target_t t = sor2_pick_target(self);
        d3 = sor2_target_d3(t);
        if (!t.found || t.dx > 0x70u ||
            sor2_r16(self + OBJ_Y) > (uint16_t)(sor2_r16(SCROLL_Y) + 0xDAu)) {
            or8(self + OBJ_DE, 0x10u);
            return d3;
        }
    }
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0x14u);
    sor2_w16(self + OBJ_STATE, 2u);
    return d3;
}

void sor2_enemy_wait_wake(uint32_t self) { (void)sor2_enemy_wait_wake_d3(self, 0u); }

/*
 * @routine $00E908
 *
 * State 4: `self` (A2) reels from a hit. The hit reaction ($00541A), and
 * from animation $12 up the hold reaction ($00552C), end the frame.
 * Thrown (+$48 bit 7) or, at the animation's end, held (+$49 bit 4):
 * animation | $0C, state $0C. At the animation's end otherwise: +$CE and
 * +$D0 cleared, animation | 0, state 2.
 */
void sor2_enemy_hit_reel(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(self + OBJ_ANIM) >= 0x12u && sor2_hold_reaction(self)) return;
    if (!bit8(self + OBJ_FLAGS_48, 0x80u)) {
        if (!last_frame(self)) return;
        if (!bit8(self + OBJ_FLAGS_49, 0x10u)) {
            sor2_w16(self + OBJ_CE, 0u);
            sor2_w16(self + OBJ_D0, 0u);
            set_anim(self, 0x00u);
            sor2_w16(self + OBJ_STATE, 2u);
            return;
        }
    }
    set_anim(self, 0x0Cu);
    sor2_w16(self + OBJ_STATE, 0x0Cu);
}

/*
 * @routine $00E964
 *
 * State $0A: `self` (A2) knocked down. While +$4A is set it counts down.
 *  - Flying (+$48 bits 2, 3 clear): it moves back and falls; in the air,
 *    thrown (+$48 bit 7) it runs the thrown hit test ($00513A, jumped
 *    to). Landed: +$49 bit 4 cleared; not thrown, its cry ($00EADE);
 *    thrown (bit 7 cleared), its second cry ($00EAEA) and the damage +$8E
 *    off the health +$80: at or below 0 (unsigned) a life is spent (+$82
 *    - 1, health + $68, +$90 = $0C) or, with none left, +$49 = 0 and
 *    state 6. Then the bounce.
 *  - Bouncing (bit 2): with the height negative it moves back and falls,
 *    returning while in the air; then height 0 and, at the animation's
 *    end, animation | $18, bit 2 cleared and bit 3 set.
 *  - Down (bit 3): at the animation's end it gets up: animation | 0,
 *    state 2, +$49 bit 4 cleared and 7 set, +$48 bit 3 cleared, +$CE and
 *    +$D0 cleared, +$50 = $1E when +$DE bit 3 is set.
 */
void sor2_enemy_knocked_down(uint32_t self) {
    const uint8_t wait = sor2_r8(self + OBJ_FREEZE);
    if (wait != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));
        return;
    }
    if (bit8(self + OBJ_FLAGS_48, 0x04u)) {
        if ((int16_t)sor2_r16(self + OBJ_HEIGHT) < 0) {
            knock_back(self);
            if (fall(self)) return;
        }
        sor2_w32(self + OBJ_HEIGHT, 0u);
        if (!last_frame(self)) return;
        set_anim(self, 0x18u);
        clear8(self + OBJ_FLAGS_48, 0x04u);
        or8(self + OBJ_FLAGS_48, 0x08u);
        return;
    }
    if (bit8(self + OBJ_FLAGS_48, 0x08u)) {
        if (!last_frame(self)) return;
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        clear8(self + OBJ_FLAGS_49, 0x10u);
        or8(self + OBJ_FLAGS_49, 0x80u);
        clear8(self + OBJ_FLAGS_48, 0x08u);
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_D0, 0u);
        if (bit8(self + OBJ_DE, 0x08u)) sor2_w16(self + OBJ_50, 0x1Eu);
        return;
    }
    knock_back(self);
    if (fall(self)) {
        if (bit8(self + OBJ_FLAGS_48, 0x80u)) sor2_thrown_hit(self);
        return;
    }
    clear8(self + OBJ_FLAGS_49, 0x10u);
    const bool thrown = bit8(self + OBJ_FLAGS_48, 0x80u);
    clear8(self + OBJ_FLAGS_48, 0x80u);
    if (!thrown) {
        sor2_enemy_cry(self);
    } else {
        sor2_enemy_cry2(self);
        const uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
        const uint16_t health = sor2_r16(self + OBJ_HEALTH);
        sor2_w16(self + OBJ_HEALTH, (uint16_t)(health - damage));
        if (health <= damage) {
            const uint16_t lives = sor2_r16(self + OBJ_LIVES);
            if (lives != 0u) {
                sor2_w16(self + OBJ_LIVES, (uint16_t)(lives - 1u));
                sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) + 0x68u));
                sor2_w16(self + OBJ_90, 0x0Cu);
            } else {
                sor2_w8(self + OBJ_FLAGS_49, 0u);
                sor2_w16(self + OBJ_STATE, 6u);
            }
        }
    }
    bounce(self);
}

/*
 * @routine $00EC22
 *
 * `self` (A2) gets free of a hold: +$CE and +$D0 cleared, +$49 bit 7 set
 * and bits 4 and 5 cleared, the height word 0, animation | 0, state 2.
 * $00EBB0 and $00EC54 end here; its caller $013382 reads no register it
 * leaves.
 */
void sor2_enemy_hold_free(uint32_t self) {
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    or8(self + OBJ_FLAGS_49, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x10u);
    clear8(self + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_HEIGHT, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/* Held, not thrown: free when the holder +$8A lets go (its +$49 bit 5
 * clear), else the hit reaction ($00541A; its result changes nothing). */
static void held(uint32_t self) {
    if (!bit8(sor2_r32(self + OBJ_HELD_BY) + OBJ_FLAGS_49, 0x20u)) {
        sor2_enemy_hold_free(self);
        return;
    }
    (void)sor2_hit_reaction(self);
}

/* Thrown: `state`, +$4A = 0, the linked object knocked off ($011BA2);
 * returns the holder's kind. */
static uint16_t start_thrown(uint32_t self, uint16_t state) {
    sor2_w16(self + OBJ_STATE, state);
    sor2_w8(self + OBJ_FREEZE, 0u);
    sor2_knock_off_linked(self);
    return sor2_r16(sor2_r32(self + OBJ_HELD_BY) + OBJ_KIND);
}

static uint16_t table16(uint32_t table, uint16_t offset) {
    return sor2_be16(sor2_data(table + (uint32_t)(int32_t)(int16_t)offset, 2u));
}

/*
 * @routine $00EBB0
 *
 * State $0C: `self` (A2) held by +$8A, facing it. Thrown (+$48 bit 7):
 * state $10 ($00EC9E), +$4A = 0, $011BA2, and the animation $2A for a
 * kind 4 holder in animation $4E or above, $2C for kind 0 in $50 or
 * above, else the word at $EC06 + the holder's kind. Otherwise held().
 */
void sor2_enemy_held_facing(uint32_t self) {
    if (!bit8(self + OBJ_FLAGS_48, 0x80u)) {
        held(self);
        return;
    }
    const uint16_t k = start_thrown(self, 0x10u);
    const uint16_t holder_anim = sor2_r16(sor2_r32(self + OBJ_HELD_BY) + OBJ_ANIM);
    uint16_t anim;
    if (k == 4u && holder_anim >= 0x4Eu) {
        anim = 0x2Au;
    } else if (k == 0u && holder_anim >= 0x50u) {
        anim = 0x2Cu;
    } else {
        anim = table16(HELD_ANIMS, k);
    }
    set_anim(self, anim);
}

/*
 * @routine $00EC54
 *
 * State $0E: held from behind. As $00EBB0, but thrown it takes state $12
 * ($00ED46) and the word at $EC82 + the holder's kind.
 */
void sor2_enemy_held_behind(uint32_t self) {
    if (!bit8(self + OBJ_FLAGS_48, 0x80u)) {
        held(self);
        return;
    }
    set_anim(self, table16(BEHIND_ANIMS, start_thrown(self, 0x12u)));
}

/*
 * @routine $00EC9E
 *
 * State $10: `self` (A2) thrown, facing the thrower. Its code is a copy of
 * the player's $00D132 (its PC-relative tables are the same addresses),
 * so it is that lift.
 */
void sor2_enemy_follow_throw_by_anim(uint32_t self) { sor2_follow_throw_by_anim(self); }

/*
 * @routine $00ED46
 *
 * State $12: `self` (A2) thrown from behind. A copy of the player's
 * $00D356, so it is that lift.
 */
void sor2_enemy_follow_throw(uint32_t self) { sor2_follow_throw(self); }

/*
 * @routine $00F03A
 *
 * An enemy `self` (A2) attacking: the hit and hold reactions ($00541A,
 * $00552C) end the frame; until the animation's end the hit test
 * ($004FB2, with the dispatcher's D3.B `d3`, which the reactions leave);
 * at its end, animation | 0 and state 2.
 */
void sor2_enemy_attack(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (!last_frame(self)) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}
