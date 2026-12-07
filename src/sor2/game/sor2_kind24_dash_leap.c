/*
 * Kind $24 enemies (state table $011DB0): state $20, the dash at a
 * player ($0125AA), and state $22, the leap attack ($01265A) (M2.2c,
 * Stage 5). Each steps through phases kept in +$CE.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_ANIM_TICK = 0x16u, /* word: the animation's frame time */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu, /* byte; bit 0: the animation's last frame shown */
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_SPEED_2E = 0x2Eu, /* long */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_SPEED_Y = 0x44u,  /* long */
    OBJ_HIT = 0x49u,      /* byte; bit 1: its attack hit */
    OBJ_HEIGHT = 0x5Eu,   /* long */
    OBJ_RISE = 0xAAu,     /* long */
    OBJ_PHASE = 0xCEu,    /* word */
    DASH_TABLE = 0x0125C4u, /* $0125AA's phase table (word offsets) */
    LEAP_TABLE = 0x012674u, /* $01265A's */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

static void next_phase(uint32_t self) {
    sor2_w16(self + OBJ_PHASE, (uint16_t)(sor2_r16(self + OBJ_PHASE) + 1u));
}

/* Where a phase table's word for +$CE sends the 68000 (JMP through it). */
static uint32_t phase_target(uint32_t table, uint16_t phase) {
    const uint32_t at = table + (uint32_t)(int32_t)(int16_t)(uint16_t)(phase * 2u);
    return at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u));
}

/* $012638: stop and stand: +$40, +$44 and +$CE cleared, animation 0,
 * state 2. */
static void dash_stand(uint32_t self) {
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w16(self + OBJ_PHASE, 0u);
    set_anim(self, 0x0000u);
    sor2_w16(self + OBJ_STATE, 0x0002u);
}

/*
 * @routine $0125AA
 *
 * Kind $24 state $20, a dash, with the dispatcher's D3.B `d3` for the
 * attack test. The hit and hold reactions first ($00541A, $00552C;
 * taken: nothing more). Then by +$CE: 0, it aims at its target
 * ($00F234, $00F618; none: it stands, $012638), triples both speeds +$2A
 * and +$2E and goes to 1; 1, it waits for the frame time +$16 to fall to
 * 5 or less (signed), then goes to 2 and runs it; 2, with the
 * animation's last frame shown (+$1E bit 0) it stands, else the wait
 * ($0127B4; waiting: nothing more), +$40/+$44 take the speeds, the attack
 * ($004FB2) and, when it hit (+$49 bit 1), +$40 and +$44 are cleared.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind24_dash(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    for (;;) {
        const uint32_t to = phase_target(DASH_TABLE, sor2_r16(self + OBJ_PHASE));
        if (to == 0x0125CAu) {
            const sor2_target_t t = sor2_pick_target(self);
            if (!t.found) {
                dash_stand(self);
                return;
            }
            (void)sor2_aim_at(self, t.target, t.dirs);
            sor2_w32(self + OBJ_SPEED_2A, sor2_r32(self + OBJ_SPEED_2A) * 3u);
            sor2_w32(self + OBJ_SPEED_2E, sor2_r32(self + OBJ_SPEED_2E) * 3u);
            next_phase(self);
            return;
        }
        if (to == 0x0125F4u) {
            if ((int16_t)sor2_r16(self + OBJ_ANIM_TICK) > 5) return;
            next_phase(self);
            continue;
        }
        if (to == 0x012606u) {
            if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
                dash_stand(self);
                return;
            }
            if (sor2_kind24_wait(self)) return;
            sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
            sor2_w32(self + OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_2E));
            sor2_enemy_hit_test(self, d3);
            if ((sor2_r8(self + OBJ_HIT) & 0x02u) != 0u) {
                sor2_w32(self + OBJ_SPEED_X, 0u);
                sor2_w32(self + OBJ_SPEED_Y, 0u);
            }
            return;
        }
        sor2_outside_slice(to);
        return;
    }
}

/* $012738: landed: height, +$40 and +$44 cleared, +$CE = 5, animation 6. */
static void leap_land(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w16(self + OBJ_PHASE, 0x0005u);
    set_anim(self, 0x0006u);
}

/* One frame in the air ($012796); true when it has landed (height not
 * negative), after $012738. */
static bool leap_air(uint32_t self) {
    sor2_kind24_jump_step(self);
    if ((int32_t)sor2_r32(self + OBJ_HEIGHT) < 0) return false;
    leap_land(self);
    return true;
}

/* A speed toward the target: num / $29 as 16.16 ($0127C2), negated when
 * `toward` is false. */
static uint32_t leap_speed(uint16_t num, bool toward) {
    const uint32_t v = sor2_kind24_ratio(num, 0x0029u);
    return toward ? v : 0u - v;
}

/*
 * @routine $01265A
 *
 * Kind $24 state $22, a leap attack, with the dispatcher's D3.B `d3` for
 * the attack test. The hit and hold reactions first ($00541A, $00552C;
 * taken: nothing more). Then by +$CE: 0 and 5, at animation frame 2 it
 * goes on to the next phase in the same frame; 1, the rise +$AA =
 * $FFFB0000, +$CE + 1, and toward its target ($00F234: |dX|, |dY| and
 * the ways, $FFFF and $0F with none) the speeds +$2A and +$2E = |dX| /
 * $29 and |dY| / $29 as 16.16 ($0127C2; negated unless the way bit is
 * set), facing way bit 0; 2, with the target under $20 across (unsigned)
 * +$CE + 1 and animation $3E, then a frame in the air ($012796); 3, the
 * wait ($0127B4), a frame in the air and, still in the air, the attack
 * ($004FB2) and +$CE + 1 when it hit (+$49 bit 1); 4, the wait and a
 * frame in the air. Landing (height not negative) clears the height and
 * speeds, +$CE = 5 and animation 6. 6: within $28 of its target
 * (|dX| + |dY|, unsigned) +$CE = 0, animation $3A and state $24; else
 * (or with none) +$CE = 0, animation 0 and state 2. The dispatcher reads
 * no register it leaves.
 */
void sor2_kind24_leap_attack(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    for (;;) {
        const uint32_t to = phase_target(LEAP_TABLE, sor2_r16(self + OBJ_PHASE));
        switch (to) {
        case 0x012682u: /* phases 0 and 5 */
            if (sor2_r16(self + OBJ_FRAME) != 0x0002u) return;
            next_phase(self);
            continue;
        case 0x012694u: {
            sor2_w32(self + OBJ_RISE, 0xFFFB0000u);
            next_phase(self);
            const sor2_target_t t = sor2_pick_target(self);
            const uint16_t dx = t.found ? t.dx : 0xFFFFu;
            const uint16_t dy = t.found ? t.dy : 0xFFFFu;
            const uint16_t ways = t.found ? t.dirs : 0x000Fu;
            sor2_w32(self + OBJ_SPEED_2A, leap_speed(dx, (ways & 0x01u) != 0u));
            sor2_w32(self + OBJ_SPEED_2E, leap_speed(dy, (ways & 0x02u) != 0u));
            sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (ways & 0x0001u)));
            return;
        }
        case 0x0126E0u: {
            const sor2_target_t t = sor2_pick_target(self);
            const uint16_t dx = t.found ? t.dx : 0xFFFFu;
            if (dx < 0x0020u) {
                next_phase(self);
                set_anim(self, 0x003Eu);
            }
            (void)leap_air(self);
            return;
        }
        case 0x012706u:
            if (sor2_kind24_wait(self)) return;
            if (leap_air(self)) return;
            sor2_enemy_hit_test(self, d3);
            if ((sor2_r8(self + OBJ_HIT) & 0x02u) != 0u) next_phase(self);
            return;
        case 0x012728u:
            if (sor2_kind24_wait(self)) return;
            (void)leap_air(self);
            return;
        case 0x01275Au: {
            const sor2_target_t t = sor2_pick_target(self);
            sor2_w16(self + OBJ_PHASE, 0u);
            if (t.found && t.dist <= 0x0028u) {
                set_anim(self, 0x003Au);
                sor2_w16(self + OBJ_STATE, 0x0024u);
            } else {
                set_anim(self, 0x0000u);
                sor2_w16(self + OBJ_STATE, 0x0002u);
            }
            return;
        }
        default:
            sor2_outside_slice(to);
            return;
        }
    }
}
