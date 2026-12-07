/*
 * The Stage 2 boss's parts, kind $38 (M2.2c): its state handlers (the
 * table at $018C30), a new set of parts from a step ($018C44) and the
 * shared move of the slot chain at $FFFA00 the handlers end with.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_X = 0x02u,         /* long */
    OBJ_Y = 0x06u,         /* long */
    OBJ_TILE = 0x0Au,      /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word */
    OBJ_FLAGS = 0x1Eu,     /* byte; bit 0: shown, bit 4: drawn this frame */
    OBJ_SLOT = 0x1Fu,      /* byte: the first slot's index at $FFFA00 */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_32 = 0x32u,        /* byte */
    OBJ_49 = 0x49u,        /* byte */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_78 = 0x78u,        /* word */
    OBJ_LIFE = 0x80u,      /* word */
    OBJ_LIVES = 0x82u,     /* word */
    OBJ_90 = 0x90u,        /* word */
    OBJ_SHOWN = 0xA8u,     /* word */
    OBJ_TICKS = 0xD0u,     /* word: the move's frames so far */
    OBJ_FACING = 0xD2u,    /* word; bit 0: X goes the other way */
    OBJ_STEP = 0xD4u,      /* word: steps left */
    OBJ_STEP_TIME = 0xD6u, /* word */
    OBJ_DE = 0xDEu,        /* byte */
    SLOTS = 0xFFFFFA00u,
    HIT_RULE = 0xFFFFFC18u, /* word: 2 keeps a player's hit from cutting the power */
    SOUND_PARTS = 0x0219u,
};

static void flag_set(uint32_t obj, uint8_t bit) { sor2_w8(obj + OBJ_FLAGS, (uint8_t)(sor2_r8(obj + OBJ_FLAGS) | bit)); }

/* The slot's index at $FFFA00 (the long A - $FFFFFA00, LSR.W #5). */
static uint8_t slot_index(uint32_t slot) { return (uint8_t)((uint16_t)(slot - SLOTS) >> 5); }

/*
 * @inside $018C54 (its tail $018C74, which $018C44 jumps into)
 *
 * With four free effect slots ($00E390) and a free enemy object
 * ($00E3B4): the enemy object and four effect slots ($00E356, taken
 * without testing C) get the state `state` (D2.W). The enemy object gets
 * the shadow X `shadow_x` (D4) and Y `y` (D1), the height `height` (D7)
 * with its low word cleared, kind $38, animation $30, +$1E = $1C, tile
 * $06E0, +$49 0, X and Y from the shadow, +$82, +$90, +$80, +$A8, +$78,
 * +$D0 0 and +$32, +$DE 0, +$D4 and +$D2 = `step` (D3.W), +$D6 = $0F, and
 * +$1F the first slot's index. Each slot is set up at `x` (D5), `y2` (D6)
 * ($018D9A) and chained to the next by +$1F, with animations $30, $31,
 * $32 and $34; the last's +$1F is $FF.
 */
static void spawn_parts(uint32_t shadow_x, uint32_t y, uint32_t x, uint32_t y2, uint32_t height, uint16_t state,
                        uint16_t step) {
    if (sor2_count_free_effects() < 4u) return;
    const sor2_slot_t e = sor2_take_any_enemy_slot();
    if (!e.found) return;
    const uint32_t obj = e.obj;
    sor2_w16(obj + OBJ_STATE, state);
    uint32_t part[4];
    for (unsigned i = 0; i < 4u; i++) {
        part[i] = sor2_take_effect_slot().obj;
        sor2_w16(part[i] + OBJ_STATE, state);
    }
    sor2_w32(obj + OBJ_SHADOW_X, shadow_x);
    sor2_w32(obj + OBJ_SHADOW_Y, y);
    sor2_w32(obj + OBJ_HEIGHT, height & 0xFFFF0000u);
    sor2_w16(obj + OBJ_KIND, 0x0038u);
    sor2_w16(obj + OBJ_ANIM, 0x0030u);
    sor2_w8(obj + OBJ_FLAGS, 0x1Cu);
    sor2_w16(obj + OBJ_TILE, 0x06E0u);
    sor2_w8(obj + OBJ_49, 0u);
    sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_SHADOW_X));
    sor2_w32(obj + OBJ_Y, sor2_r32(obj + OBJ_SHADOW_Y));
    sor2_w16(obj + OBJ_LIVES, 0u);
    sor2_w16(obj + OBJ_90, 0u);
    sor2_w16(obj + OBJ_LIFE, 0u);
    sor2_w16(obj + OBJ_SHOWN, 0u);
    sor2_w16(obj + OBJ_78, 0u);
    sor2_w8(obj + OBJ_32, 0u);
    sor2_w8(obj + OBJ_DE, 0u);
    sor2_w16(obj + OBJ_TICKS, 0u);
    sor2_w16(obj + OBJ_STEP, step);
    sor2_w16(obj + OBJ_STEP_TIME, 0x000Fu);
    sor2_w16(obj + OBJ_FACING, step);
    static const uint16_t anims[4] = {0x0030u, 0x0031u, 0x0032u, 0x0034u};
    uint32_t prev = obj;
    for (unsigned i = 0; i < 4u; i++) {
        sor2_w8(prev + OBJ_SLOT, slot_index(part[i]));
        sor2_part_setup(part[i], x, y2);
        sor2_w16(part[i] + OBJ_ANIM, anims[i]);
        prev = part[i];
    }
    sor2_w8(prev + OBJ_SLOT, 0xFFu);
}

/*
 * @routine $018C44
 *
 * A new set of parts ($018C54's tail) at X `x` (D0) and Y `y` (D1) with
 * the height `height` (D7) and the state `state` (D2.W) and step `step`
 * (D3.W): the parts at X `x` and Y `height + y`, the enemy object's
 * shadow at `x`, `y`. It keeps D1-D7 and A0-A4; its callers ($018DEE,
 * $018E10, $018E8A, after $018E1A) read none of the registers it leaves.
 */
void sor2_kind56_spawn_parts(uint32_t x, uint32_t y, uint32_t height, uint16_t state, uint16_t step) {
    spawn_parts(x, y, x, height + y, height, state, step);
}

/*
 * @routine $018EDE
 *
 * Move the first two slots of `self`'s (A2) chain (+$1F): $018FC6, then
 * the next slot's $018FF4, with `facing` (the caller's D5, +$D2). Returns
 * the second slot (A0), which its callers ($018F1C, $018F30) read.
 */
uint32_t sor2_kind56_nudge_first(uint32_t self, uint32_t facing) {
    const uint32_t a = sor2_part_nudge_a(sor2_r8(self + OBJ_SLOT), facing);
    return sor2_part_nudge_b(sor2_r8(a + OBJ_SLOT), facing);
}

/*
 * The code at $018E96, kind $38's state 2 and the end of its other
 * states: +$1E bit 4 cleared when bit 0 is set; +$D0 counts the frames.
 * At frame $1B the object frees its slots ($00570A) and leaves play
 * (state, +$49 and +$1E 0). Until frame 2 the first two slots move
 * ($018EDE); at 3 they move and are marked drawn (+$1E bit 4) with sound
 * $0219; up to 6 all four move; at 7 all four move and the last two are
 * marked; after that each moves and is unmarked ($018F9E), and when the
 * last is shown (+$1E bit 0) the object frees its slots and leaves play.
 * The slots move with +$D2's bit 0 as the facing.
 */
static void parts_move(uint32_t self) {
    const uint8_t f = sor2_r8(self + OBJ_FLAGS);
    if ((f & 0x01u) != 0u) sor2_w8(self + OBJ_FLAGS, (uint8_t)(f & ~0x10u));
    const uint32_t facing = sor2_r16(self + OBJ_FACING);
    const uint16_t t = (uint16_t)(sor2_r16(self + OBJ_TICKS) + 1u);
    sor2_w16(self + OBJ_TICKS, t);
    uint32_t a;
    if (t == 0x1Bu) {
        /* falls to the release below */
    } else if (t <= 2u) {
        sor2_kind56_nudge_first(self, facing);
        return;
    } else if (t == 3u) {
        a = sor2_part_nudge_a(sor2_r8(self + OBJ_SLOT), facing);
        flag_set(a, 0x10u);
        a = sor2_part_nudge_b(sor2_r8(a + OBJ_SLOT), facing);
        flag_set(a, 0x10u);
        sor2_sound_request(SOUND_PARTS);
        return;
    } else if (t <= 6u) {
        a = sor2_kind56_nudge_first(self, facing);
        a = sor2_part_nudge_c(sor2_r8(a + OBJ_SLOT), facing);
        sor2_part_nudge_d(sor2_r8(a + OBJ_SLOT), facing);
        return;
    } else if (t == 7u) {
        a = sor2_kind56_nudge_first(self, facing);
        a = sor2_part_nudge_c(sor2_r8(a + OBJ_SLOT), facing);
        flag_set(a, 0x10u);
        a = sor2_part_nudge_d(sor2_r8(a + OBJ_SLOT), facing);
        flag_set(a, 0x10u);
        return;
    } else {
        a = sor2_part_nudge_a(sor2_r8(self + OBJ_SLOT), facing);
        sor2_part_unmark(a);
        a = sor2_part_nudge_b(sor2_r8(a + OBJ_SLOT), facing);
        sor2_part_unmark(a);
        a = sor2_part_nudge_c(sor2_r8(a + OBJ_SLOT), facing);
        sor2_part_unmark(a);
        a = sor2_part_nudge_d(sor2_r8(a + OBJ_SLOT), facing);
        sor2_part_unmark(a);
        if ((sor2_r8(a + OBJ_FLAGS) & 0x01u) == 0u) return;
    }
    sor2_free_slot_chain(self);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_49, 0u);
    sor2_w8(self + OBJ_FLAGS, 0u);
}

/*
 * @inside $018E74 (its suffix $018E96, kind $38's state 2)
 */
void sor2_kind56_move(uint32_t self) { parts_move(self); }

/*
 * @inside $018E74 (its suffix $018E90, kind $38's state 4)
 *
 * The attack against the players ($004FB2, with the dispatcher's D3.B
 * `d3`), then the move ($018E96).
 */
void sor2_kind56_attack(uint32_t self, uint8_t d3) {
    sor2_enemy_hit_test(self, d3);
    parts_move(self);
}

/* A step when +$D4 is not 0 and +$D6 counts down to 0: $018E1A, then
 * new parts ($018C44) in state `state`. Returns whether it stepped, and
 * the step's D3.B in `d3`. */
static bool step_spawn(uint32_t self, uint16_t state, uint8_t *d3) {
    if (sor2_r16(self + OBJ_STEP) == 0u) return false;
    const uint16_t time = (uint16_t)(sor2_r16(self + OBJ_STEP_TIME) - 1u);
    sor2_w16(self + OBJ_STEP_TIME, time);
    if (time != 0u) return false;
    const sor2_part_step_t s = sor2_part_step(self);
    sor2_kind56_spawn_parts(s.x, s.y, s.height, state, s.step);
    *d3 = (uint8_t)s.step;
    return true;
}

/*
 * @routine $018E74
 *
 * Kind $38's state 8: a step ($018E1A) that spawns the next parts in
 * state 8 when +$D4 is not 0 and +$D6 counts down to 0, then the attack
 * against the players ($004FB2) with `d3` (the dispatcher's D3.B, or the
 * step's D3.W after a step), then the move ($018E96). The enemy pass
 * reads none of the registers it leaves.
 */
void sor2_kind56_step_attack(uint32_t self, uint8_t d3) {
    step_spawn(self, 0x0008u, &d3);
    sor2_enemy_hit_test(self, d3);
    parts_move(self);
}

/*
 * @routine $018DC2
 *
 * Kind $38's state $0A: the hit test ($004CBE, `d3` the dispatcher's
 * D3.B) with $FFFC18 = 2 for it (restored after), then a step that
 * spawns the next parts in state $0A as $018E74 does, then the move
 * ($018E96). The enemy pass reads none of the registers it leaves.
 */
void sor2_kind56_step_hit(uint32_t self, uint8_t d3) {
    const uint16_t rule = sor2_r16(HIT_RULE);
    sor2_w16(HIT_RULE, 0x0002u);
    sor2_hit_test(self, d3);
    sor2_w16(HIT_RULE, rule);
    step_spawn(self, 0x000Au, &d3);
    parts_move(self);
}
