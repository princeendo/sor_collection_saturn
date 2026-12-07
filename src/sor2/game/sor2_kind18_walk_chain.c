/*
 * Enemy kind $18 (state table $016B6A): state 2, walking about, which
 * may end in a lunge that throws a chain of seven objects (M2.2c,
 * Stage 4).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_POS_X = 0x02u,     /* long */
    OBJ_POS_Y = 0x06u,     /* long */
    OBJ_ATTR = 0x0Au,      /* word: sprite attributes */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (the byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,    /* byte */
    OBJ_ANIM_PREV = 0x10u, /* word */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte */
    OBJ_CHAIN = 0x1Fu,     /* byte: the next chain slot's number, $FF last */
    OBJ_X = 0x20u,         /* long */
    OBJ_Y = 0x24u,         /* long */
    OBJ_SPEED_2A = 0x2Au,  /* long */
    OBJ_SPEED_2E = 0x2Eu,  /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte */
    OBJ_HIT = 0x49u,       /* byte; bit 7: can be hit */
    OBJ_TIMER_4C = 0x4Cu,  /* word */
    OBJ_SPEED_5A = 0x5Au,  /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long; its high word the height */
    OBJ_OWNER = 0x78u,     /* long: the object that threw it */
    OBJ_THROWN = 0xAAu,    /* long: the object it threw */
    OBJ_CRY = 0xC0u,       /* word: frames until it may cry again */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    OBJ_ODDS_FC = 0xFCu,   /* byte */
    OBJ_ODDS_FD = 0xFDu,   /* byte */
    OBJ_ODDS_FE = 0xFEu,   /* byte; bits 0, 1: how it ends a move */
    MOVE_TABLE = 0x016E08u, /* word offsets by +$CE */
    EFFECT_BASE = 0xFFFFFA00u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

/* $016FC8: stand: +$CE and +$D0 cleared, animation $38, state $18. */
static void stand_ready(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0x0038u);
    sor2_w16(self + OBJ_STATE, 0x0018u);
}

/* $01704E on: `item` (A0 from $010F6C) and six effect slots ($00E356)
 * become kind $18 objects of state $22, chained by +$1F. */
static void throw_chain(uint32_t self, uint32_t item) {
    sor2_w32(item + OBJ_OWNER, self);
    sor2_w32(self + OBJ_THROWN, item);
    const uint16_t attr = (uint16_t)(sor2_r16(self + OBJ_ATTR) & 0x9FFFu);
    uint32_t link = item;
    sor2_w16(link + OBJ_STATE, 0x0022u);
    sor2_w16(link + OBJ_KIND, 0x0018u);
    sor2_w16(link + OBJ_ATTR, attr);
    sor2_w16(link + OBJ_ANIM_PREV, 0xFFFFu);
    sor2_w8(link + OBJ_HIT, 0u);
    sor2_w8(link + OBJ_FLAGS_1E, 0u);
    sor2_w8(link + OBJ_FLAGS_48, 0u);
    sor2_w32(link + OBJ_X, sor2_r32(self + OBJ_X));
    sor2_w32(link + OBJ_Y, sor2_r32(self + OBJ_Y));
    sor2_w16(link + OBJ_Y, (uint16_t)(sor2_r16(link + OBJ_Y) + 1u));
    sor2_w32(link + OBJ_POS_X, sor2_r32(link + OBJ_X));
    sor2_w32(link + OBJ_POS_Y, sor2_r32(link + OBJ_Y));
    sor2_w32(link + OBJ_SPEED_5A, 0u);
    sor2_w32(link + OBJ_HEIGHT, 0u);
    sor2_w32(link + OBJ_SPEED_X, 0u);
    sor2_w32(link + OBJ_SPEED_Y, 0u);
    sor2_w16(link + OBJ_TIMER_4C, 0x0096u);
    for (unsigned i = 0; i < 6u; i++) {
        const uint32_t slot = sor2_take_effect_slot().obj;
        sor2_w16(slot + OBJ_STATE, 0x0022u);
        sor2_w16(slot + OBJ_KIND, 0x0018u);
        sor2_w16(slot + OBJ_ATTR, (uint16_t)(sor2_r16(self + OBJ_ATTR) & 0x9FFFu));
        sor2_w8(slot + OBJ_FLAGS_1E, 0u);
        sor2_w8(link + OBJ_CHAIN, (uint8_t)((uint16_t)(slot - EFFECT_BASE) >> 5));
        link = slot;
    }
    sor2_w8(link + OBJ_CHAIN, 0xFFu);
}

/* $016FF8: lunge at the target ($00F234, $00F618: half the aim added to
 * the speeds, facing the X speed's way), state $1E, and with six free
 * effect slots and an item object, throw the chain. No target, too few
 * slots or no item object: stand ($016FC8). */
static void lunge(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found) {
        stand_ready(self);
        return;
    }
    const sor2_pos_t aim = sor2_aim_at(self, t.target, t.dirs);
    sor2_w32(self + OBJ_SPEED_2E, sor2_r32(self + OBJ_SPEED_2E) + (uint32_t)((int32_t)aim.y >> 1));
    sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) & ~0x01u));
    const uint32_t vx = sor2_r32(self + OBJ_SPEED_2A) + (uint32_t)((int32_t)aim.x >> 1);
    sor2_w32(self + OBJ_SPEED_2A, vx);
    if ((vx & 0x80000000u) == 0u) sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) | 0x01u));
    sor2_w16(self + OBJ_MOVE, 0u);
    set_anim(self, 0x0034u);
    sor2_w16(self + OBJ_STATE, 0x001Eu);
    if (sor2_count_free_effects() < 6u) {
        stand_ready(self);
        return;
    }
    const sor2_slot_t item = sor2_take_item_slot();
    if (!item.found) {
        stand_ready(self);
        return;
    }
    throw_chain(self, item.obj);
}

/* $016FC0: by +$FE: bit 1 set and bit 0 clear, or bit 0 set and a random
 * byte of $80 or more, lunge; otherwise stand. */
static void lunge_or_stand(uint32_t self) {
    const uint8_t fe = sor2_r8(self + OBJ_ODDS_FE);
    if ((fe & 0x02u) == 0u) {
        stand_ready(self);
        return;
    }
    if ((fe & 0x01u) != 0u && (uint8_t)sor2_random() < 0x80u) {
        stand_ready(self);
        return;
    }
    lunge(self);
}

/* $016F58: decide anew from where the target ($00F342) is. */
static void decide(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if (t.dist > 0x00B8u) {
        sor2_enemy_move6(self);
        return;
    }
    if (t.dy > 7u || (sor2_r8(t.target + OBJ_HIT) & 0x80u) == 0u) {
        if (sor2_enemy_choose_move(self)) lunge(self);
        return;
    }
    if (t.dx >= 0x0032u || sor2_r16(t.target + OBJ_ANIM) >= 0x0030u || sor2_r16(t.target + OBJ_HEIGHT) != 0u) {
        lunge_or_stand(self);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0x0008u);
    const uint8_t base = sor2_r8(self + OBJ_ODDS_FC);
    const uint16_t r = sor2_random_below8(sor2_r8(self + OBJ_ODDS_FD));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)((r & 0xFF00u) | (uint8_t)(r + base)));
}

/* $016EA8: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $016F2A: one step of the walk ($00EFA0, animation 2), then count. */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 0x0002u);
    count_down(self);
}

/* $016E72: stand (animation 0) and count down; below zero decide anew;
 * otherwise, when +$C0 is 0, +$C0 = $50, +$D0 = $32 and sound $0221. */
static void stand(uint32_t self) {
    set_anim(self, 0x0000u);
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) {
        decide(self);
        return;
    }
    if (sor2_r16(self + OBJ_CRY) != 0u) return;
    sor2_w16(self + OBJ_CRY, 0x0050u);
    sor2_w16(self + OBJ_MOVE_D0, 0x0032u);
    sor2_sound_request(0x0221u);
}

/* $016F10: a target that can be hit, level (|dY| at most 6) and within
 * $A0 across makes it decide anew; otherwise it walks. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_HIT) & 0x80u) != 0u && t->dy <= 6u && t->dx < 0x00A0u) {
        decide(self);
        return;
    }
    walk(self);
}

/*
 * @routine $016DD6
 *
 * Kind $18 state 2 (table $016B6A): +$C0 counts down to 0; the hit and
 * hold reactions ($00541A, $00552C; taken: nothing more). With a target
 * ($00F342, which the move code reads: A0, |dX|, |dY|) it faces it every
 * eighth frame ($00F06A) and runs the move kind +$CE's code (the word
 * offsets at $016E08): 0 stand ($016E72), 1 check and walk, 2-6 a way
 * ($00F496, $00F5B2 from +$D4, $00F520 from +$D4, $00F496 ^ 4, $00F496
 * + +$D4) and walk (2-4 after the check), 7 move kind 5 ($00F1E8), a new
 * pick ($00F234) and kind 5's code, 8 count down to state $16
 * (animation $32). Without one: with a player in play ($00F234) it faces
 * it, +$D0 = 2 and stands off at $88 ($00F5B2: +$D2, +$D6 = $0C, walk;
 * none or at the distance: stand); with none, +$D0 = 1 or a move kind
 * other than 0 and 1 wanders ($00F088), kind 0 stands, kind 1 walks.
 * Deciding anew ($016F58) can make it lunge at a player and throw a
 * chain of an item object and six effect slots. The dispatcher reads no
 * register it leaves.
 */
void sor2_kind18_walk_chain(uint32_t self) {
    const uint16_t cry = sor2_r16(self + OBJ_CRY);
    if (cry != 0u) sor2_w16(self + OBJ_CRY, (uint16_t)(cry - 1u));
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        const sor2_target_t p = sor2_pick_target(self);
        if (p.found) {
            sor2_face_target_every8(self, p.dirs);
            sor2_w16(self + OBJ_MOVE_D0, 0x0002u);
            const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x0088u);
            if (!so.found || (so.way & 0x8000u) != 0u) {
                stand(self);
                return;
            }
            sor2_w16(self + OBJ_MOVE_D2, so.way);
            sor2_w16(self + OBJ_MOVE_D6, 0x000Cu);
            walk(self);
            return;
        }
        if (sor2_r16(self + OBJ_MOVE_D0) != 1u) {
            const uint16_t move = sor2_r16(self + OBJ_MOVE);
            if (move == 0u) {
                stand(self);
                return;
            }
            if (move == 1u) {
                walk(self);
                return;
            }
        }
        sor2_enemy_wander(self);
        return;
    }
    sor2_face_target_every8(self, t.dirs);
    for (;;) {
        const uint32_t at = MOVE_TABLE + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r16(self + OBJ_MOVE) * 2u);
        const uint32_t to = at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u));
        switch (to) {
        case 0x016E72u: /* 0 */
            stand(self);
            return;
        case 0x016F10u: /* 1 */
            check(self, &t);
            return;
        case 0x016F04u: /* 2 */
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            check(self, &t);
            return;
        case 0x016EC2u: { /* 3 */
            const sor2_stand_off_t so = sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4));
            if (!so.found || (so.way & 0x8000u) != 0u) {
                stand(self);
                return;
            }
            sor2_w16(self + OBJ_MOVE_D2, so.way);
            check(self, &t);
            return;
        }
        case 0x016EB2u: /* 4 */
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            check(self, &t);
            return;
        case 0x016EDCu: /* 5 */
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            walk(self);
            return;
        case 0x016EF0u: /* 6 */
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            walk(self);
            return;
        case 0x016E1Au: /* 7 */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 0x016F36u: { /* 8 */
            const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
            sor2_w16(self + OBJ_MOVE_D0, n);
            if ((n & 0x8000u) == 0u) return;
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x0016u);
            set_anim(self, 0x0032u);
            return;
        }
        default:
            sor2_outside_slice(to);
            return;
        }
    }
}
