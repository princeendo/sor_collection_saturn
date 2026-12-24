/* Batch 53: the bosses, types $55 to $58. A handler runs a few checks, then its state +$30:
 * 0 to 2 are its own, 3 to $A are common to the four. On the 68000 some of the checks drop
 * their return address, which ends the handler: here they return true. */
#include "sor1_game.h"

enum { STAGE = 0xFFFF02, PLAYING = 0xFFFF18 };

static int16_t s16(uint32_t a) { return (int16_t)sor1_r16(a); }
static void add16(uint32_t a, uint32_t v) { sor1_w16(a, (uint16_t)(sor1_r16(a) + v)); }
static uint8_t add8(uint32_t a, uint32_t v) {
    const uint8_t sum = (uint8_t)(sor1_r8(a) + v);
    sor1_w8(a, sum);
    return sum;
}
static void neg32(uint32_t a) { sor1_w32(a, 0u - sor1_r32(a)); }
static uint32_t object_at(uint32_t a) { return 0xFF0000u | sor1_r16(a); }
static bool faces_left(uint32_t object) { return (sor1_r8(object + 9u) & 2u) != 0u; }
static void face_left(uint32_t object) { sor1_w8(object + 9u, sor1_r8(object + 9u) | 2u); }
static bool on_ground(uint32_t boss) { return sor1_r16(boss + 0x4Cu) == sor1_r16(boss + 0x18u); }

/* Set a bit; whether it was set already. */
static bool set_bit(uint32_t a, uint8_t bit) {
    const uint8_t old = sor1_r8(a);
    sor1_w8(a, old | bit);
    return (old & bit) != 0u;
}
/* Clear a bit; whether it was set. */
static bool clear_bit(uint32_t a, uint8_t bit) {
    const uint8_t old = sor1_r8(a);
    sor1_w8(a, (uint8_t)(old & ~bit));
    return (old & bit) != 0u;
}

/* @inside $01589C
 * Start animation `offset` of a boss's type (the table at $0158B4). */
static void animation(uint32_t boss, uint16_t offset) {
    const uint32_t table = 0x0158B4u + (uint32_t)(sor1_r8(boss) - 0x55u) * 4u;
    sor1_animation_start(boss, sor1_be32(sor1_data(table, 4u)), offset);
}

/* @inside $01586A
 * The same, for the way it is turned (+9). */
static void animation_turned(uint32_t boss, uint16_t offset) {
    animation(boss, (uint16_t)(offset | (sor1_r8(boss + 9u) & 2u)));
}

/* @inside $017AAE
 * Back to state 1. */
static void state_1(uint32_t boss) {
    sor1_w8(boss + 0x30u, 1u);
    sor1_boss_animation_0(boss);
}

/* Take strength off; whether some is left. */
static bool strength_left(uint32_t boss, uint8_t hit) {
    const int32_t left = s16(boss + 0x32u) - hit;
    sor1_w16(boss + 0x32u, (uint16_t)left);
    return left > 0;
}

static void land_sound(void) { sor1_sound_queue(0xA3u); }

/* @inside $016AEC
 * Whether the handler ends here. With nobody in the game, a boss past state 0 stands still
 * (bit 2 of +1 clear: its frames stop). When $FFFA1A is set, each boss with strength goes once (bit 0 of
 * +$56, clear again while $FFFA1B is set) to state $A, for the player $FFFA1C names. */
static bool special_starts(uint32_t boss) {
    const uint8_t state = sor1_r8(boss + 0x30u);
    (void)set_bit(boss + 1u, 4u);
    if (sor1_r8(PLAYING) == 0u) {
        if (state == 0u) return false;
        (void)clear_bit(boss + 1u, 4u);
        return true;
    }
    if (sor1_r8(0xFFFA1Au) == 0u) {
        (void)clear_bit(boss + 0x56u, 1u);
        return false;
    }
    if (sor1_r8(0xFFFA1Bu) != 0u) (void)clear_bit(boss + 0x56u, 1u);
    if (state == 0u || set_bit(boss + 0x56u, 1u) || state == 0x0Au || s16(boss + 0x32u) <= 0) return false;
    const bool second = sor1_r8(0xFFFA1Cu) != 0u;
    sor1_w16(boss + 0x70u, second ? 0xB880u : 0xB800u);
    sor1_w8(boss + 0x76u, 0x14u);
    sor1_w8(boss + 0x30u, 0x0Au);
    (void)clear_bit(boss + 1u, 4u);
    sor1_w16(boss + 0x54u, second ? 0x0186u : 0x012Cu);
    sor1_w8(boss + 0x66u, 0u);
    sor1_w8(boss + 0x67u, 0u);
    sor1_w8(boss + 0x68u, 0u);
    sor1_w8(boss + 0x6Au, 0u);
    return true;
}

/* A boss goes to state 3, thrown up and back. */
static void thrown(uint32_t boss, uint32_t across, uint32_t up) {
    sor1_w32(boss + 0x1Cu, across);
    sor1_w32(boss + 0x24u, up);
    sor1_w32(boss + 0x20u, 0u);
    (void)set_bit(boss + 1u, 4u);
    sor1_w8(boss + 0x63u, 2u);
    sor1_w8(boss + 0x62u, 0x1Eu);
    sor1_w8(boss + 0x30u, 3u);
    sor1_w8(boss + 0x67u, 0u);
    const bool left = faces_left(boss);
    if (left) neg32(boss + 0x1Cu);
    sor1_boss_animation_face(boss, left ? 0x0Au : 8u);
    sor1_boss_move(boss);
}

/* @inside $016A1A
 * Whether the handler ends here: a boss in state 1, 2 or $A is thrown when $FFFA53 asks for it,
 * one bit for each of two (+$5D). It is turned left, but in stage 8. */
static bool all_thrown(uint32_t boss) {
    const uint8_t asked = sor1_r8(0xFFFA53u), number = sor1_r8(boss + 0x5Du), state = sor1_r8(boss + 0x30u);
    if (asked == 0u) return false;
    sor1_left_d2 = 0u;
    sor1_w8(0xFFFA53u, number == 0u ? 0u : (uint8_t)(asked & ~(1u << ((number - 1u) & 7u))));
    if (state == 0u || (state >= 3u && state <= 9u)) return false;
    sor1_w8(boss + 9u, (uint8_t)((sor1_r8(boss + 9u) & 0xFDu) | (sor1_r16(STAGE) != 7u ? 2u : 0u)));
    thrown(boss, 0xFFFD0000u, 0xFFFB0000u);
    return true;
}

/* @inside $017C36
 * Whether the handler ends here: a boss hit by the object at +$70 for +$6C goes to state 3,
 * turned to it, and is held no more (+$66). A light hit on the ground leaves it held, turned to its
 * holder, or away from one that holds it from behind (bit 2 of +$66). */
static bool hit(uint32_t boss) {
    const uint8_t strength = sor1_r8(boss + 0x6Cu);
    sor1_w8(boss + 0x6Cu, 0u);
    if (sor1_r8(boss + 0x6Du) != 0u || strength == 0u) return false;
    uint32_t by = object_at(boss + 0x70u);
    uint8_t frames = 0x1Eu;
    sor1_boss_stop(boss);
    if (!strength_left(boss, strength)) {
        sor1_beaten_cry(boss);
        sor1_w8(boss + 0x66u, 0u);
        (void)set_bit(boss + 0x37u, 2u);
    } else {
        sor1_sound_queue(0xB2u);
        if (!clear_bit(boss + 0x37u, 1u) && on_ground(boss)) {
            frames = 8u;
            if (sor1_r8(boss + 0x66u) != 0u) by = object_at(boss + 0x64u);
        } else if (sor1_r8(boss + 0x66u) != 0u) {
            sor1_w8(boss + 0x66u, 0u);
            (void)set_bit(boss + 0x37u, 2u);
        }
    }
    if (frames != 8u) {
        sor1_w32(boss + 0x1Cu, 0xFFFB0000u);
        sor1_w32(boss + 0x24u, 0xFFFB0000u);
        sor1_w8(boss + 0x63u, 2u);
    }
    sor1_w8(boss + 0x62u, frames);
    sor1_w8(boss + 0x30u, 3u);
    sor1_w8(boss + 0x67u, 0u);
    sor1_w16(boss + 8u, 8u);
    if (((sor1_r16(by + 0x10u) - sor1_r16(boss + 0x10u)) & 0x8000u) != 0u) {
        face_left(boss);
        neg32(boss + 0x1Cu);
    }
    if ((sor1_r8(boss + 0x66u) & 4u) != 0u) sor1_w8(boss + 9u, sor1_r8(boss + 9u) ^ 2u);
    sor1_boss_move(boss);
    sor1_boss_animation(boss);
    return true;
}

/* @inside $017CF2
 * Whether the handler ends here: for a boss that is held (bit 0 of +$66), what the player who
 * holds it (+$64) does, +$7D: 0 and 8 let go, 1 and 2 hold it from either side (state 4), 3
 * and 4 hit it, 5 to 7 throw it (states 6 to 8). The jump table goes no further than 9. */
static bool held(uint32_t boss, uint32_t *target) {
    static const struct { uint8_t bit, keep, animation, state, frames; uint32_t table; bool behind; } k_holds[8] = {
        [1] = { 2u, 3u, 0x0Cu, 4u, 0u, 0x017D76u, false },
        [2] = { 4u, 5u, 0x10u, 4u, 0u, 0x017DB0u, true },
        [5] = { 8u, 9u, 0x0Cu, 6u, 0x2Du, 0x017DF4u, true },
        [6] = { 8u, 9u, 0x10u, 7u, 0x2Du, 0x017E90u, true },
        [7] = { 16u, 9u, 0x0Cu, 8u, 0x32u, 0x017ED6u, false },
    };
    const uint8_t flags = sor1_r8(boss + 0x66u);
    if ((flags & 1u) == 0u) return false;
    const uint32_t player = object_at(boss + 0x64u);
    const uint8_t does = sor1_r8(player + 0x7Du);
    *target = player;
    if (does == 0u || does == 8u) {
        sor1_w8(boss + 0x66u, 0u);
        if ((flags & 0xFEu) == 0u) return false;
        state_1(boss);
        return true;
    }
    if (does >= 9u) return false;
    if (does == 3u || does == 4u) {
        if (does == 4u) (void)set_bit(boss + 0x37u, 1u);
        sor1_w8(boss + 0x6Cu, does == 4u ? 3u : 2u);
        sor1_w16(boss + 0x70u, (uint16_t)player);
        return false;
    }
    if ((flags & k_holds[does].bit) != 0u) return false;
    sor1_w8(boss + 0x66u, (flags | k_holds[does].bit) & k_holds[does].keep);
    sor1_w16(boss + 8u, k_holds[does].animation);
    if (k_holds[does].behind) sor1_boss_stand_behind(boss, player, k_holds[does].table);
    else sor1_boss_stand(boss, player, k_holds[does].table);
    sor1_w8(boss + 0x30u, k_holds[does].state);
    sor1_boss_stop(boss);
    if (k_holds[does].state == 4u) {
        sor1_w8(boss + 0x67u, 0u);
        sor1_boss_animation(boss);
    } else {
        sor1_w8(boss + 0x62u, k_holds[does].frames);
        sor1_w8(boss + 0x63u, 3u);
        sor1_list_join(boss);
    }
    return true;
}

/* @inside $017B52
 * Whether the handler ends here. Who touches the boss (sor1_touch()): `touch` is how, and
 * `target` becomes the other one, but for 4, which also lets go of the boss. 3 holds it, unless
 * another player has it: then that one is the target and the other's hold is cleared. 2 and 5
 * hit it; an object of type $0C that hits it on the ground sends it to state 9. */
static bool touched(uint32_t boss, uint32_t *target, uint8_t *touch) {
    const uint32_t before = *target;
    *touch = sor1_touch(boss);
    if (*touch == 0u) return false;
    const uint32_t other = object_at(boss + 0x3Eu);
    if (*touch == 4u) {
        (void)clear_bit(boss + 0x66u, 1u);
        return false;
    }
    *target = other;
    if (*touch == 1u) {
        sor1_w8(other + 0x7Du, 0u);
    } else if (*touch == 3u) {
        if (!set_bit(boss + 0x66u, 1u)) {
            sor1_w16(boss + 0x64u, (uint16_t)other);
        } else if ((before & 0xFFFFu) != (other & 0xFFFFu)) {
            sor1_w8(other + 0x7Cu, 0u);
            sor1_w8(other + 0x7Du, 0u);
            *target = object_at(boss + 0x64u);
        }
    } else if (sor1_r8(boss + 0x62u) != 0u) {
        return false;
    } else if (sor1_r8(boss + 0x6Du) != 0u) {
        sor1_w8(other + 0x7Cu, 0u);
        sor1_w8(other + 0x7Du, 0u);
    } else if (*touch == 2u) {
        sor1_w8(boss + 0x6Cu, sor1_r8(other + 0x34u));
        sor1_w16(boss + 0x70u, (uint16_t)other);
    } else {
        if (other >= 0xFFC900u && sor1_r8(other) == 0x0Cu) {
            if (sor1_r32(boss + 0x4Cu) != sor1_r32(boss + 0x18u)) return false;
            sor1_w16(boss + 0x70u, sor1_r16(other + 0x52u));
            sor1_w8(boss + 0x30u, 9u);
            sor1_w8(boss + 0x62u, 0x1Eu);
            animation_turned(boss, 0u);
            return true;
        }
        sor1_w8(boss + 0x6Cu, other >= 0xFFC900u ? sor1_r8(other + 0x34u) : 1u);
        sor1_w16(boss + 0x70u, sor1_r16(other + (other >= 0xFFC900u ? 0x52u : 0x3Eu)));
        (void)set_bit(boss + 0x37u, 1u);
        sor1_sound_queue(0xB2u);
    }
    return false;
}

/* The three checks, in the order every state makes them. */
static bool struck(uint32_t boss, uint32_t *target, uint8_t *touch) {
    return hit(boss) || held(boss, target) || touched(boss, target, touch);
}

/* @inside $01647A
 * State 5: 8 frames, or $6E for a beaten boss, whose last one also beats every enemy when
 * bit 6 of $FFFA05 is set. */
static void lies(uint32_t boss) {
    sor1_w8(boss + 0x66u, 0u);
    sor1_w8(boss + 0x30u, 5u);
    if (s16(boss + 0x32u) > 0) {
        sor1_w8(boss + 0x62u, 8u);
        sor1_boss_animation_face(boss, 0x1Cu);
        return;
    }
    sor1_w8(boss + 0x62u, 0x6Eu);
    if ((sor1_r8(0xFFFA05u) & 0x40u) == 0u) return;
    if (sor1_r8(boss + 0x5Du) != 0u) {
        const uint32_t other = object_at(boss + 0x5Eu);
        if (s16(other + 0x32u) > 0 || sor1_r8(boss + 0x58u) != 0u) return;
        sor1_w8(other + 0x58u, 1u);
    }
    sor1_enemies_beat();
}

/* @inside $0163D0
 * State 3: thrown or pushed back, +$62 frames, with +$63 bounces. */
static void state_3(uint32_t boss) {
    sor1_boss_x_to(boss, object_at(boss + 0x70u));
    const uint8_t bounces = sor1_r8(boss + 0x63u), frames = sor1_r8(boss + 0x62u);
    if (bounces != 0u) sor1_left_d2 = sor1_r16(boss + 0x4Eu);
    if (bounces == 0u) {
        if (sor1_r16(boss + 8u) <= 0x0Au) add16(boss + 0x10u, (frames & 1u) != 0u ? 0xFFFEu : 2u);
    } else if (sor1_r32(boss + 0x4Cu) != sor1_r32(boss + 0x18u)) {
        const uint32_t speed = sor1_r32(boss + 0x24u) + 0x00010000u;
        sor1_w32(boss + 0x24u, speed);
        if (speed == 0u && bounces == 2u) add16(boss + 8u, 0x0Cu);
    } else {
        sor1_w8(boss + 0x63u, bounces - 1u);
        if (bounces == 1u) {
            sor1_w32(boss + 0x1Cu, 0u);
            sor1_w32(boss + 0x24u, 0u);
        } else {
            sor1_w32(boss + 0x24u, 0xFFFD0000u);
            add16(boss + 8u, 4u);
        }
        land_sound();
    }
    if (add8(boss + 0x62u, 0xFFu) != 0u) {
        sor1_boss_move(boss);
        return;
    }
    const uint8_t hold = sor1_r8(boss + 0x66u);
    if (hold != 0u) {
        sor1_w8(boss + 0x30u, 4u);
        animation_turned(boss, (hold & 2u) != 0u ? 0x0Cu : 0x10u);
    } else if (sor1_r16(boss + 8u) <= 0x0Au) {
        state_1(boss);
    } else {
        lies(boss);
    }
}

/* @inside $0164CA
 * State 4: held. The original also stays in it when its state is 3, which it cannot be. */
static void state_4(uint32_t boss) {
    uint32_t target = object_at(boss + 0x64u);
    uint8_t touch;
    sor1_boss_x_to(boss, target);
    if (struck(boss, &target, &touch)) return;
    if (clear_bit(boss + 0x37u, 4u)) sor1_w8(boss + 0x66u, 0u);
    if ((sor1_r8(boss + 0x66u) & 1u) == 0u) state_1(boss);
}

/* @inside $0164FC
 * State 5: a boss with strength left gets up; a beaten one blinks and goes. */
static void state_5(uint32_t boss) {
    if (s16(boss + 0x32u) > 0) {
        (void)set_bit(boss + 0x4Bu, 1u);
        if (add8(boss + 0x62u, 0xFFu) == 0u) state_1(boss);
        return;
    }
    (void)set_bit(boss + 1u, 1u);
    const uint8_t left = add8(boss + 0x62u, 0xFFu);
    const bool last = (sor1_r8(0xFFFA05u) & 0x40u) != 0u;
    if (left > 0x5Au) {
        if ((left & 2u) != 0u) (void)clear_bit(boss + 1u, 1u);
        return;
    }
    if (left != 0u && left != 0x5Au) return;
    if (left == 0x5Au ? !last : sor1_r8(boss + 0x5Du) == 0u && !last) {
        sor1_enemy_off();
        sor1_link_clear(boss);
        sor1_boss_score(boss);
    } else if (left == 0x5Au) {
        sor1_boss_score(boss);
        return;
    } else {
        if (sor1_r8(boss + 0x5Du) == 0u) {
            sor1_w16(0xFFFB0Cu, 0x0040u);
            sor1_w8(0xFFFA71u, 1u);
        }
        sor1_link_clear(boss);
    }
    sor1_object_clear(boss);
}

/* The end of a frame of states 6 to 8. */
static void throw_frame(uint32_t boss) {
    if (add8(boss + 0x62u, 0xFFu) != 0u) {
        sor1_boss_move(boss);
        return;
    }
    sor1_list_leave(boss);
    lies(boss);
}

/* What type $57 does to the player who throws it: `frames` of +$62 are left out. */
static void throw_57(uint32_t boss, uint32_t player, uint8_t frames) {
    sor1_w8(player + 0x7Cu, 1u);
    sor1_w8(player + 0x7Du, 1u);
    sor1_w8(boss + 0x34u, sor1_r8(boss + 0x4Au));
    (void)add8(boss + 0x62u, 0u - (uint32_t)frames);
    (void)add8(boss + 0x63u, 0xFFu);
    add16(boss + 0x14u, 1u);
}
/* After that, a player with no strength loses bit 1 of +$59. */
static void throw_57_dead(uint32_t player) {
    if (sor1_r16(player + 0x32u) == 0u) (void)clear_bit(player + 0x59u, 2u);
}

static void half_across(uint32_t boss) {
    sor1_w32(boss + 0x1Cu, (uint32_t)((int32_t)sor1_r32(boss + 0x1Cu) >> 1));
}
static void still(uint32_t boss) {
    sor1_w32(boss + 0x1Cu, 0u);
    sor1_w32(boss + 0x24u, 0u);
}

/* @inside $01659A
 * State 6: thrown forward by the player at +$64. */
static void state_6(uint32_t boss) {
    const uint32_t player = object_at(boss + 0x64u);
    const uint8_t bounces = sor1_r8(boss + 0x63u), frame = sor1_r8(boss + 0x62u);
    const bool type_57 = sor1_r8(boss) == 0x57u;
    if (bounces == 0u) {
        throw_frame(boss);
        return;
    }
    if (type_57 && frame < 0x24u) throw_57_dead(player);
    if (type_57 && frame == 0x24u) throw_57(boss, player, 8u);
    if (type_57 && frame == 0x1Bu) sor1_w32(player + 0x24u, 0u);
    if (frame == 0x29u) {
        sor1_w16(boss + 8u, type_57 ? 0x34u : 0x20u);
        sor1_w16(boss + 0x24u, 0xFFFBu);
        add16(boss + 0x18u, 0u - (type_57 ? 0x30u : 0x40u));
        uint32_t speed = type_57 ? 0u : 8u, aside = type_57 ? 0x10u : 0x20u;
        if (faces_left(player)) {
            speed = 0u - speed;
            aside = 0u - aside;
            face_left(boss);
        }
        sor1_w16(boss + 0x1Cu, (uint16_t)speed);
        add16(boss + 0x10u, aside);
    } else if (frame < 0x29u && !(type_57 && frame == 0x1Bu)) {
        sor1_left_d2 = sor1_r16(boss + 0x4Cu);
        if (!on_ground(boss)) {
            add16(boss + 0x24u, 2u);
        } else {
            const uint8_t left = add8(boss + 0x63u, 0xFFu);
            if (left == 0u) {
                still(boss);
                land_sound();
            } else if (left == 1u) {
                half_across(boss);
                sor1_w16(boss + 0x24u, 0xFFFEu);
                if (type_57) sor1_shake_start();
                else if (strength_left(boss, 4u)) land_sound();
                else sor1_beaten_cry(boss);
            } else {
                sor1_w16(boss + 0x24u, 0xFFF8u);
                add16(boss + 8u, 0xFFF8u);
                sor1_shake_start();
            }
        }
    }
    throw_frame(boss);
}

/* Move a boss to where its type is at this point of state 8's throw (sor1_type_offsets()),
 * `across` its speed; with `turn` both the other way, and the boss turned left. */
static void throw_place(uint32_t boss, uint16_t row, bool turn, uint32_t across) {
    uint16_t x, height;
    sor1_type_offsets(boss, row, &x, &height);
    if (turn) {
        face_left(boss);
        x = (uint16_t)(0u - x);
        across = 0u - across;
    }
    add16(boss + 0x10u, x);
    add16(boss + 0x18u, height);
    sor1_w16(boss + 0x1Cu, (uint16_t)across);
}

/* Off the ground again, back. */
static void throw_back(uint32_t boss, uint32_t across, uint32_t up) {
    sor1_w32(boss + 0x1Cu, across);
    sor1_w32(boss + 0x24u, up);
    land_sound();
    if (faces_left(boss)) neg32(boss + 0x1Cu);
}

/* @inside $016702
 * State 7: thrown back over the player at +$64. */
static void state_7(uint32_t boss) {
    const uint32_t player = object_at(boss + 0x64u);
    const bool type_57 = sor1_r8(boss) == 0x57u;
    if (sor1_r8(boss + 0x63u) != 0u) {
        const uint8_t frame = sor1_r8(boss + 0x62u);
        uint16_t row = 0xFFFFu;
        if (frame == 0x28u) {
            row = 0u;
            sor1_w16(boss + 8u, 0x14u);
        } else if (type_57) {
            if (frame < 0x26u) throw_57_dead(player);
            if (frame == 0x26u) {
                throw_57(boss, player, 0x0Au);
                add16(boss + 0x18u, 0xFFF8u);
                add16(boss + 0x10u, faces_left(boss) ? 0xFFF0u : 0x10u);
                throw_back(boss, 0xFFFF0000u, 0xFFFE0000u);
                throw_frame(boss);
                return;
            }
            if (frame == 0x1Bu) sor1_w32(player + 0x24u, 0u);
        } else if (frame == 0x24u) {
            row = 8u;
        } else if (frame == 0x20u) {
            if (!strength_left(boss, 5u)) sor1_beaten_cry(boss);
            sor1_shake_start();
            sor1_w16(boss + 8u, 0x20u);
            row = 0x10u;
        }
        if (row != 0xFFFFu) {
            uint16_t x, height;
            sor1_type_offsets(boss, row, &x, &height);
            (void)add8(boss + 0x63u, 0xFFu);
            if (faces_left(player)) {
                x = (uint16_t)(0u - x);
                face_left(boss);
            }
            add16(boss + 0x10u, 0u - (uint32_t)x);
            add16(boss + 0x18u, height);
        }
    }
    const uint8_t left = sor1_r8(boss + 0x62u);
    if (left == 0x1Du && !type_57) {
        throw_back(boss, 0xFFFA0000u, 0xFFFA0000u);
    } else if (left < 0x1Du) {
        const uint16_t animation_now = sor1_r16(boss + 8u);
        if (!on_ground(boss)) {
            add16(boss + 0x24u, 2u);
        } else if (sor1_r32(boss + 0x1Cu) != 0u) {
            if (animation_now == 0x18u || animation_now == 0x1Au) {
                still(boss);
            } else {
                sor1_boss_animation_away(boss, 0x18u);
                throw_back(boss, 0xFFFD0000u, 0xFFFD0000u);
            }
        }
    }
    throw_frame(boss);
}

/* @inside $0168CC
 * State 8: the third throw of the player at +$64. */
static void state_8(uint32_t boss) {
    const uint32_t player = object_at(boss + 0x64u);
    const bool type_57 = sor1_r8(boss) == 0x57u;
    const uint8_t frame = sor1_r8(boss + 0x62u);
    if (sor1_r8(boss + 0x63u) == 0u) {
        throw_frame(boss);
        return;
    }
    if (type_57) {
        if (frame < 0x29u) throw_57_dead(player);
        if (frame == 0x29u) throw_57(boss, player, 8u);
        if (frame == 0x27u) sor1_w32(player + 0x24u, 0u);
    } else if (frame == 0x21u) {
        add16(boss + 8u, 0xFFF4u);
    }
    if (frame == 0x2Du) {
        sor1_w16(boss + 8u, type_57 ? 0x34u : 0x20u);
        if (type_57) sor1_w16(boss + 0x24u, 0xFFFCu);
        throw_place(boss, 0x18u, !faces_left(player), 0u);
    } else if (frame == 0x29u && !type_57) {
        sor1_w16(boss + 0x24u, 0xFFF8u);
        throw_place(boss, 0x20u, !faces_left(player), 7u);
    } else if (frame < (type_57 ? 0x2Du : 0x29u)) {
        if (!on_ground(boss)) {
            add16(boss + 0x24u, 2u);
        } else {
            const uint8_t left = add8(boss + 0x63u, 0xFFu);
            if (left == 0u) {
                still(boss);
                land_sound();
            } else if (left == 1u) {
                sor1_shake_start();
                half_across(boss);
                sor1_w16(boss + 0x24u, 0xFFFAu);
                if (!type_57 && !strength_left(boss, 4u)) sor1_beaten_cry(boss);
            } else {
                sor1_w16(boss + 0x24u, 0xFFFEu);
                add16(boss + 8u, 4u);
                land_sound();
            }
        }
    }
    throw_frame(boss);
}

/* @inside $016B88
 * State 9: it trembles for +$62 frames and can be struck. */
static void state_9(uint32_t boss) {
    uint32_t target = object_at(boss + 0x70u);
    uint8_t touch;
    (void)set_bit(boss + 1u, 4u);
    if (struck(boss, &target, &touch)) return;
    const uint8_t left = add8(boss + 0x62u, 0xFFu);
    if (left == 0u) {
        sor1_w8(boss + 0x68u, 0u);
        sor1_w8(boss + 0x67u, 0u);
        state_1(boss);
        return;
    }
    (void)clear_bit(boss + 1u, 4u);
    animation_turned(boss, (left & 2u) != 0u ? 0u : 0x0Cu);
}

/* @inside $016A60
 * State $A: +$54 frames, on the ground after the first +$76; then it loses 10 and is
 * thrown. */
static void state_a(uint32_t boss) {
    if (sor1_r16(boss + 0x54u) == 0u) {
        if (strength_left(boss, 0x0Au)) {
            thrown(boss, 0xFFFD0000u, 0xFFFB0000u);
        } else {
            sor1_beaten_cry(boss);
            thrown(boss, 0xFFFC0000u, 0xFFFB0000u);
        }
        return;
    }
    add16(boss + 0x54u, 0xFFFFu);
    if (sor1_r8(boss + 0x76u) == 0u || add8(boss + 0x76u, 0xFFu) != 0u) return;
    sor1_w32(boss + 0x18u, sor1_r32(boss + 0x4Cu));
    animation_turned(boss, 0u);
}

/* States 3 to $A. */
static void common_state(uint32_t boss) {
    static void (*const k_states[8])(uint32_t) = { state_3, state_4, state_5, state_6, state_7, state_8, state_9, state_a };
    k_states[sor1_r8(boss + 0x30u) - 3u](boss);
}

/* What a boss's state 0 ends with: its strength and first animation. */
static void enters(uint32_t boss, uint32_t target, uint32_t animations) {
    sor1_w16(boss + 0x64u, (uint16_t)target);
    sor1_w8(boss + 1u, 0x0Cu);
    sor1_boss_strength(boss);
    sor1_w8(boss + 0x34u, sor1_r8(boss + 0x4Au));
    sor1_state_next(boss, animations, 0u, 0x225Cu);
}

/* 4 pixels a frame, or 4.5 for the second of two. */
static uint32_t speed_4(uint32_t boss) { return sor1_r8(boss + 0x5Du) == 2u ? 0x00048000u : 0x00040000u; }

/* Out of the field: the way back in X and depth, for `frames` in +$5C, two or six less for
 * the second of two. Whether it is. */
static bool outside(uint32_t boss, uint32_t target, uint32_t in_depth, uint8_t frames, uint8_t second) {
    const int16_t x = s16(boss + 0x28u);
    if (x >= 0x80 && x < 0x1C0) return false;
    sor1_w32(boss + 0x1Cu, x < 0x120 ? 0x00040000u : 0xFFFC0000u);
    sor1_w32(boss + 0x20u, sor1_r16(target + 0x14u) >= 0x38u ? 0u - in_depth : in_depth);
    sor1_w8(boss + 0x5Cu, sor1_r8(boss + 0x5Du) == 2u ? second : frames);
    return true;
}

/* The target's speed in X (whole pixels), positive when it goes away from the boss. */
static int16_t goes_away(uint32_t boss, uint32_t target) {
    const uint16_t speed = sor1_r16(target + 0x1Cu);
    return (int16_t)(sor1_r8(boss + 0x60u) != 0u ? 0u - speed : speed);
}

/* --- type $55 ($00B3A2) --- */

/* @inside $016234
 * Whether the handler ends here: near a target in a state sor1_note_state() knows (+$79),
 * type $55 goes past it in depth, state 2, with a part and a copy. */
static bool boss_55_slips(uint32_t boss) {
    if (sor1_r8(boss + 0x79u) == 0u || sor1_r16(boss + 0x52u) >= 0x12u || sor1_r16(boss + 0x50u) >= 0x78u) return false;
    sor1_w32(boss + 0x20u, sor1_r8(boss + 0x61u) != 0u ? 0xFFFC0000u : 0x00040000u);
    sor1_w8(boss + 0x67u, 1u);
    sor1_w8(boss + 0x68u, 0x0Au);
    sor1_w8(boss + 0x6Du, 1u);
    (void)clear_bit(boss + 1u, 4u);
    sor1_boss_copy(boss);
    sor1_w8(boss + 0x30u, 2u);
    sor1_boss_part_98(boss);
    sor1_boss_move(boss);
    sor1_w8(boss + 0x78u, 0u);
    sor1_w8(boss + 0x7Bu, 0u);
    sor1_boss_animation_face(boss, 4u);
    return true;
}

/* @inside $01605E */
static void boss_55_goes(uint32_t boss, uint32_t across) {
    sor1_w32(boss + 0x1Cu, across);
    sor1_boss_depth_keep(boss);
    sor1_boss_move(boss);
}

/* Near enough to attack, in X by the way the target goes, and in depth. */
static bool boss_55_near(uint32_t boss, uint32_t target) {
    const uint16_t x = sor1_r16(boss + 0x50u), depth = sor1_r16(boss + 0x52u);
    const int16_t away = goes_away(boss, target);
    return x >= 0x18u && x < (away == 0 ? 0x58u : away < 0 ? 0x68u : 0x50u) &&
           depth < (sor1_r8(boss + 0x61u) != 0u ? 0x0Au : 0x1Cu) && sor1_r8(boss + 0x66u) == 0u;
}

/* @inside $01606A
 * Keep a distance in X, and go the other way than the target in depth. */
static void boss_55_apart(uint32_t boss, uint32_t target) {
    const bool second = sor1_r8(boss + 0x5Du) == 2u, before = sor1_r8(boss + 0x60u) != 0u;
    const uint16_t x = sor1_r16(boss + 0x50u);
    if (x <= (second ? 0x88u : 0x78u)) sor1_w32(boss + 0x1Cu, before ? 0x00010000u : 0xFFFF0000u);
    else if (x >= (second ? 0x98u : 0x90u)) sor1_w32(boss + 0x1Cu, before ? 0xFFFF0000u : 0x00010000u);
    uint32_t depth = 0u - sor1_r32(target + 0x20u);
    if (depth == 0u && sor1_r16(target + 0x1Cu) != 0u) depth = 0xFFFF0000u;
    else if (second) depth = (depth & 0xFFFF0000u) | ((depth + 0x8000u) & 0xFFFFu);
    sor1_w32(boss + 0x20u, depth);
    sor1_boss_move(boss);
}

/* @inside $015F98 */
static void boss_55_walks(uint32_t boss, uint32_t target) {
    const uint32_t speed = speed_4(boss);
    if (sor1_r8(boss + 0x7Bu) >= 0x78u) {
        sor1_w8(boss + 0x7Bu, 0u);
        if (sor1_r8(boss + 0x77u) != 0u) {
            boss_55_apart(boss, target);
            return;
        }
        if (sor1_r16(target + 0x14u) >= 0x10u) {
            sor1_w8(boss + 0x67u, 1u);
            return;
        }
    }
    if (outside(boss, target, speed, 0x28u, 0x22u)) {
        sor1_w8(boss + 0x67u, 2u);
        sor1_boss_move(boss);
        return;
    }
    const bool before = (sor1_r8(boss + 0x60u) & 0x80u) != 0u;
    if (sor1_r16(boss + 0x50u) < 0x19u || before != faces_left(target)) {
        boss_55_apart(boss, target);
    } else if (sor1_r16(boss + 0x50u) < 0x48u && sor1_r16(boss + 0x52u) < 0x20u) {
        boss_55_goes(boss, 0u);
    } else {
        boss_55_goes(boss, before ? 0u - speed : speed);
    }
}

/* @inside $015EDA */
static void boss_55_state_1(uint32_t boss) {
    uint8_t touch;
    sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);
    uint32_t target = sor1_player_pick(boss, 0u);
    sor1_boss_target_safe(boss, target);
    sor1_boss_face(boss, target);
    if (struck(boss, &target, &touch)) return;
    (void)add8(boss + 0x78u, 1u);
    (void)add8(boss + 0x7Bu, 1u);
    if (sor1_r8(boss + 0x77u) == 0u && boss_55_near(boss, target)) {
        sor1_w8(boss + 0x67u, 0u);
        sor1_w8(boss + 0x7Bu, 0u);
        (void)add8(boss + 0x30u, 1u);
        add16(boss + 8u, 4u);
        sor1_boss_animation(boss);
        sor1_boss_part_98(boss);
        return;
    }
    if (boss_55_slips(boss)) return;
    if (sor1_r8(boss + 0x78u) >= 0x0Au) sor1_w8(boss + 0x78u, 0u);
    switch (sor1_r8(boss + 0x67u) & 0x7Fu) {
    case 0:
        boss_55_walks(boss, target);
        return;
    case 1: /* $0160D0 */
        if (boss_55_slips(boss)) return;
        if (sor1_r16(target + 0x14u) < 0x14u || sor1_r16(boss + 0x50u) < 0x19u) sor1_w8(boss + 0x67u, 0u);
        boss_55_goes(boss, (sor1_r8(boss + 0x60u) & 0x80u) != 0u ? 0u - speed_4(boss) : speed_4(boss));
        return;
    default: /* $016106 */
        if (add8(boss + 0x5Cu, 0xFFu) == 0u) {
            sor1_w8(boss + 0x67u, 0u);
            sor1_w32(boss + 0x1Cu, 0u);
        }
        sor1_boss_move(boss);
        return;
    }
}

/* @inside $016118 */
static void boss_55_state_2(uint32_t boss) {
    uint32_t target = object_at(boss + 0x72u);
    uint8_t touch;
    sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);
    sor1_boss_target_safe(boss, target);
    sor1_boss_distances(boss, target);
    if (struck(boss, &target, &touch)) return;
    if (touch == 1u) sor1_w8(target + 0x7Du, 1u);
    sor1_w8(boss + 0x79u, 0u);
    const uint16_t x = sor1_r16(boss + 0x50u), depth = sor1_r16(boss + 0x52u);
    switch (sor1_r8(boss + 0x67u) & 0x7Fu) {
    case 0: /* $016158 */
        if ((sor1_r8(PLAYING) & 1u) != 0u) sor1_note_state(boss, sor1_r8(0xFFB830u));
        if ((sor1_r8(PLAYING) & 2u) != 0u) sor1_note_state(boss, sor1_r8(0xFFB8B0u));
        if (boss_55_slips(boss) || sor1_r8(boss + 0x0Au) != 0x13u) return;
        add16(boss + 0x10u, faces_left(boss) ? 0xFFF8u : 8u);
        state_1(boss);
        return;
    case 1: /* $01619E */
        sor1_w8(boss + 0x6Du, 1u);
        sor1_note_state(boss, sor1_r8(target + 0x30u));
        if (sor1_r8(boss + 0x79u) == 0u || depth >= 0x1Au) (void)add8(boss + 0x67u, 1u);
        break;
    default: /* $0161C6 */
        sor1_w8(boss + 0x6Du, 1u);
        if (x >= 0x18u && x < 0x40u && depth < (sor1_r8(boss + 0x61u) != 0u ? 6u : 0x18u)) {
            sor1_w8(boss + 0x67u, 0u);
            sor1_w8(boss + 0x6Du, 0u);
            (void)set_bit(boss + 1u, 4u);
            sor1_boss_stop(boss);
            return;
        }
        /* The original tests bit 1 of the high byte of the target's animation (+8). */
        const uint32_t aside = (sor1_r8(target + 8u) & 2u) != 0u ? 0xFFE8u : 0x18u;
        const uint16_t to = (uint16_t)(sor1_r16(target + 0x10u) + aside - sor1_r16(boss + 0x10u));
        sor1_w32(boss + 0x1Cu, (to & 0x8000u) != 0u ? 0xFFF80000u : 0x00080000u);
        sor1_boss_depth_keep(boss);
        break;
    }
    sor1_boss_copy(boss);
    sor1_boss_move(boss);
}

/* @routine $00B3A2
 * The boss of type $55. */
void sor1_boss_55_step(uint32_t boss) {
    if (special_starts(boss) || all_thrown(boss)) return;
    sor1_state_clear(boss);
    switch (sor1_r8(boss + 0x30u)) {
    case 0: { /* $015E9A */
        const bool two = (sor1_r8(boss + 0x40u) & 0x7Fu) != 0u;
        sor1_w32(boss + 0x4Cu, sor1_r32(boss + 0x18u));
        const uint8_t number = sor1_r8(boss + 0x5Du);
        sor1_w8(boss + 0x5Du, 0u); /* sor1_boss_enter() makes it 2 when it finds the other one */
        sor1_boss_enter(boss);
        const bool found = sor1_r8(boss + 0x5Du) != 0u;
        if (!found) sor1_w8(boss + 0x5Du, number);
        /* $FF: what the search for the other one leaves in D7 when it finds none. */
        const uint32_t target = sor1_player_pick(boss, two && !found ? 0xFFu : 0u);
        sor1_w32(boss + 0x1Cu, 0xFFFF0000u);
        enters(boss, target, 0x02E44Au);
        return;
    }
    case 1:
        boss_55_state_1(boss);
        return;
    case 2:
        boss_55_state_2(boss);
        return;
    default:
        common_state(boss);
        return;
    }
}

/* --- type $56 ($00B3A8): it throws a part, type $96 (+$6E) --- */

/* The next of its steps (+$67), with an animation and $1C frames in +$78. */
static void boss_56_next(uint32_t boss, uint16_t offset) {
    sor1_w8(boss + 0x78u, 0x1Cu);
    (void)add8(boss + 0x67u, 1u);
    sor1_boss_animation_face(boss, offset);
}
/* @inside $01700E */
static void boss_56_again(uint32_t boss) {
    sor1_w8(boss + 0x67u, 0u);
    sor1_w8(boss + 0x78u, 0u);
    sor1_boss_animation_face(boss, 0u);
}
/* @inside $017032 */
static void boss_56_across(uint32_t boss, uint32_t speed) {
    sor1_boss_stop(boss);
    sor1_w32(boss + 0x1Cu, speed);
    boss_56_next(boss, 0x28u);
}
/* @inside $0170C8 */
static void boss_56_depth(uint32_t boss) {
    sor1_boss_stop(boss);
    sor1_w8(boss + 0x67u, 5u);
    sor1_w32(boss + 0x20u, sor1_r8(boss + 0x61u) != 0u ? 0xFFFF0000u : 0x00010000u);
}
/* @inside $017088
 * Go on, at $40 to $200 in X (+$28), a pixel a frame slower toward an edge that is near, then back. */
static void boss_56_moves(uint32_t boss) {
    const uint16_t x = sor1_r16(boss + 0x28u);
    if ((uint16_t)(0x40u - x) < 0x8000u) add16(boss + 0x10u, 0x40u - (uint32_t)x);
    else if ((uint16_t)(0x200u - x) >= 0x8000u) add16(boss + 0x10u, 0x200u - (uint32_t)x);
    if ((uint16_t)(x - 0x60u) >= 0x8000u) add16(boss + 0x1Cu, 1u);
    else if ((uint16_t)(x - 0x1E0u) < 0x8000u) add16(boss + 0x1Cu, 0xFFFFu);
    sor1_boss_move(boss);
}
/* @inside $017084 */
static void boss_56_sways(uint32_t boss) {
    sor1_boss_sway(boss, 0u);
    boss_56_moves(boss);
}

/* @inside $016E88
 * Step 8: straight at the target. */
static void boss_56_charges(uint32_t boss) {
    sor1_w8(boss + 0x67u, 8u);
    sor1_w32(boss + 0x1Cu, sor1_r8(boss + 0x60u) != 0u ? 0xFFFC0000u : 0x00040000u);
    if (sor1_r16(boss + 8u) != 0u) sor1_boss_animation_0(boss);
    sor1_boss_move(boss);
}

/* Near enough to attack: in X by the way the target goes or, standing, looks. */
static bool boss_56_near(uint32_t boss, uint32_t target) {
    const int16_t away = goes_away(boss, target);
    const bool looks = ((sor1_r8(target + 0x31u) & 2u) != 0u) == (sor1_r8(boss + 0x60u) != 0u);
    const uint16_t reach = away < 0 ? 0x78u : away > 0 || !looks ? 0x50u : 0x68u;
    return sor1_r16(boss + 0x50u) < reach && sor1_r16(boss + 0x52u) < (sor1_r8(boss + 0x61u) != 0u ? 8u : 0x10u);
}

/* @inside $017132
 * Step 7: charge at a target that looks away, or take back the part, once it is in its
 * state 2. */
static void boss_56_catches(uint32_t boss, uint32_t target) {
    if (clear_bit(boss + 0x6Au, 1u)) {
        boss_56_again(boss);
        return;
    }
    if (faces_left(target) == (sor1_r8(boss + 0x60u) != 0u) && sor1_r16(boss + 0x50u) < 0xE0u && sor1_r16(boss + 0x52u) < 0x14u) {
        boss_56_charges(boss);
        return;
    }
    const uint32_t part = object_at(boss + 0x6Eu);
    if (sor1_r8(part) == 0u) {
        boss_56_again(boss);
        return;
    }
    if (sor1_r8(part + 0x30u) != 2u) {
        boss_56_moves(boss);
        return;
    }
    const uint16_t depth = sor1_r16(boss + 0x14u), ground = sor1_r16(part + 0x52u);
    sor1_w32(boss + 0x20u, depth == ground ? 0u : depth > ground ? 0xFFFF0000u : 0x00010000u);
    const int16_t apart = (int16_t)(sor1_r16(boss + 0x10u) + (faces_left(boss) ? 0xFFE8u : 0x18u) - sor1_r16(part + 0x10u));
    if (apart >= 8 || apart <= -8) {
        boss_56_moves(boss);
        return;
    }
    sor1_object_clear(part);
    boss_56_again(boss);
}

/* The steps 0 to 9 (+$67) of its state 1. */
static void boss_56_walks(uint32_t boss, uint32_t target) {
    const uint8_t step = sor1_r8(boss + 0x67u) & 0x7Fu;
    const uint16_t x = sor1_r16(boss + 0x50u), depth = sor1_r16(boss + 0x52u);
    const bool before = sor1_r8(boss + 0x60u) != 0u;
    switch (step) {
    case 0: /* $016F96 */
        if (sor1_r8(boss + 0x78u) == 0u) {
            if (!clear_bit(boss + 0x6Au, 1u)) {
                sor1_boss_stop(boss);
                if (x < 0xC0u) boss_56_depth(boss);
                else boss_56_next(boss, 0x2Cu);
                return;
            }
            sor1_w8(boss + 0x78u, 0x20u);
            sor1_w32(boss + 0x1Cu, before ? 0x00018000u : 0xFFFE8000u);
        }
        (void)add8(boss + 0x78u, 0xFFu);
        sor1_boss_depth_keep(boss);
        sor1_boss_move(boss);
        return;
    case 5: /* $0170E4 */
        if (clear_bit(boss + 0x6Au, 1u)) {
            boss_56_again(boss);
        } else if (sor1_r16(boss + 0x14u) == 0u || sor1_r16(boss + 0x14u) == 0x70u) {
            neg32(boss + 0x20u);
            boss_56_moves(boss);
        } else if (depth >= 0x14u) {
            boss_56_moves(boss);
        } else {
            sor1_boss_stop(boss);
            sor1_w8(boss + 0x78u, 0x24u);
            (void)add8(boss + 0x67u, 1u);
            sor1_boss_animation_face(boss, 0x30u);
        }
        return;
    case 7:
        boss_56_catches(boss, target);
        return;
    case 8: /* $016F68 */
        (void)clear_bit(boss + 0x6Au, 1u);
        if (x >= 0xE0u || (x < 0x28u && depth >= 0x10u)) {
            sor1_w32(boss + 0x1Cu, 0u);
            sor1_w8(boss + 0x67u, 0u);
        }
        sor1_boss_depth_close(boss);
        sor1_boss_move(boss);
        return;
    case 9: /* $016F56 */
        if (add8(boss + 0x5Cu, 0xFFu) == 0u) {
            sor1_w8(boss + 0x67u, 0u);
            sor1_w32(boss + 0x1Cu, 0u);
        }
        sor1_boss_move(boss);
        return;
    default:
        break;
    }
    /* Steps 1 to 4 and 6 wait for +$78 frames; steps 2 to 4 and 6 go on moving. */
    if (add8(boss + 0x78u, 0xFFu) != 0u) {
        if (step == 2u || step == 4u) boss_56_sways(boss);
        else if (step != 1u) boss_56_moves(boss);
        return;
    }
    if (step == 6u) { /* $017120 */
        (void)add8(boss + 0x67u, 1u);
        sor1_boss_animation_face(boss, 0x34u);
        return;
    }
    if (clear_bit(boss + 0x6Au, 1u)) {
        boss_56_again(boss);
        return;
    }
    if (step == 1u) { /* $016FFE */
        boss_56_across(boss, (x >= 0x80u) != before ? 0x00010000u : 0xFFFF0000u);
    } else if (step == 3u) { /* $01705C */
        const uint32_t speed = depth >= 0x90u ? 0x00018000u : 0x00010000u;
        boss_56_across(boss, before ? 0u - speed : speed);
    } else if (step == 2u && x < 0x14u) { /* $01703E */
        sor1_boss_stop(boss);
        boss_56_next(boss, 0x24u);
    } else {
        boss_56_depth(boss);
    }
}

/* @inside $016DA0
 * Without its part, or with one past its state 0, it makes a new one in steps 0 to 5, and
 * what the original then takes for the target is the end of the search for a place. */
static void boss_56_state_1(uint32_t boss) {
    uint8_t touch;
    sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);
    uint32_t target = sor1_boss_target(boss);
    sor1_boss_target_safe(boss, target);
    sor1_boss_face(boss, target);
    if (struck(boss, &target, &touch)) return;
    const uint8_t step = sor1_r8(boss + 0x67u);
    const uint32_t part = object_at(boss + 0x6Eu);
    if (step < 6u && (sor1_r8(part) == 0u || sor1_r8(part + 0x30u) != 0u)) target = sor1_boss_part_96(boss);
    (void)clear_bit(boss + 0x6Au, 1u);
    if (outside(boss, target, 0x00040000u, 0x48u, 0x46u)) {
        sor1_w8(boss + 0x67u, 9u);
        if ((sor1_r16(boss + 8u) & 0xFFFDu) != 0x28u) sor1_boss_animation_face(boss, 0x28u);
        sor1_boss_move(boss);
        return;
    }
    if (sor1_r8(boss + 0x77u) == 0u) {
        const uint16_t x = sor1_r16(boss + 0x50u);
        if (x < 0x78u) (void)set_bit(boss + 0x6Au, 1u);
        if (step != 8u && x < 0x78u && x >= 0x28u && sor1_r16(boss + 0x52u) < 0x14u) {
            boss_56_charges(boss);
            return;
        }
        if (boss_56_near(boss, target)) {
            const uint8_t frame = sor1_r8(boss + 0x0Au);
            sor1_w8(boss + 0x67u, 0u);
            sor1_w8(boss + 0x78u, 0u);
            (void)add8(boss + 0x30u, 1u);
            sor1_sound_queue(0xA6u);
            sor1_boss_animation_face(boss, 4u);
            if (frame != 2u) sor1_w8(boss + 0x0Au, 1u);
            return;
        }
    }
    boss_56_walks(boss, target);
}

/* @routine $00B3A8
 * The boss of type $56. */
void sor1_boss_56_step(uint32_t boss) {
    uint32_t target = 0u;
    uint8_t touch;
    if (special_starts(boss) || all_thrown(boss)) return;
    switch (sor1_r8(boss + 0x30u)) {
    case 0: /* $016D0A */
        sor1_w32(boss + 0x4Cu, sor1_r32(boss + 0x18u));
        sor1_boss_enter(boss);
        enters(boss, sor1_boss_target(boss), 0x02E8B4u);
        return;
    case 1:
        boss_56_state_1(boss);
        return;
    case 2: /* $0171CC */
        sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);
        if (struck(boss, &target, &touch)) return;
        if (touch == 1u) sor1_w8(target + 0x7Du, 1u);
        if (sor1_r8(boss + 0x0Au) == 8u) state_1(boss);
        return;
    default:
        common_state(boss);
        return;
    }
}

/* --- type $57 ($00B3AE) --- */

/* @inside $017A34
 * Give it animation `offset` of its own table but go on in the frame it has. */
static void boss_57_animation(uint32_t boss, uint16_t offset) {
    sor1_w16(boss + 8u, offset);
    const uint32_t at = 0x02EF62u + (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(0x02EF62u + offset, 2u));
    const uint8_t *entry = sor1_data(at, 4u);
    const uint16_t frames = sor1_be16(entry + 2);
    sor1_w8(boss + 0x0Cu, entry[1]);
    const uint8_t *boxes = sor1_data(at + 1u + (frames & 0x7FFFu) + ((frames & 0x8000u) != 0u ? 2u : 0u), 2u);
    sor1_w8(boss + 2u, boxes[0]);
    sor1_w8(boss + 3u, boxes[1]);
}

/* @inside $017744
 * Go on, no further than $50 to $1F0 in X. */
static void boss_57_moves(uint32_t boss) {
    const int16_t x = s16(boss + 0x28u);
    if (x < 0x50) add16(boss + 0x10u, 0x50u - (uint32_t)x);
    else if (x >= 0x1F0) add16(boss + 0x10u, 0x1F0u - (uint32_t)x);
    sor1_boss_move(boss);
}

/* An eighth of a pixel a frame faster, up to 6. */
static void boss_57_faster(uint32_t speed) {
    const uint32_t now = sor1_r32(speed);
    uint32_t next = ((now & 0x80000000u) != 0u ? 0u - now : now) + 0x2000u;
    if (next > 0x00060000u) next = 0x00060000u;
    sor1_w32(speed, (now & 0x80000000u) != 0u ? 0u - next : next);
}

/* The speed in depth to arrive with the target's X, up to 6 pixels a frame. The 68000's
 * division leaves the dividend when the result is over 32767. */
static uint32_t boss_57_depth_speed(uint32_t boss) {
    uint32_t frames = sor1_r16(boss + 0x50u) >> 1;
    if (frames == 0u) frames = 1u;
    const uint32_t depth = (uint32_t)sor1_r16(boss + 0x52u) << 8;
    const uint32_t speed = depth / frames > 0x7FFFu ? depth & 0xFFFFu : depth / frames;
    return speed >= 0x0600u ? 0x00060000u : speed << 8;
}

/* The next step of its dash: its animation, turned the way it faces. */
static void boss_57_next(uint32_t boss, uint16_t offset) {
    (void)add8(boss + 0x67u, 1u);
    boss_57_animation(boss, (uint16_t)(offset | (sor1_r8(boss + 9u) & 2u)));
}

/* @inside $0175BA */
static void boss_57_state_1(uint32_t boss) {
    const uint16_t depth = sor1_r16(boss + 0x52u);
    const bool before = sor1_r8(boss + 0x60u) != 0u;
    if (sor1_r8(boss + 0x67u) != 0u) {
        if (add8(boss + 0x68u, 0xFFu) != 0u) return;
        sor1_w8(boss + 0x67u, 0u);
        sor1_boss_animation_0(boss);
        return;
    }
    const uint32_t speed = sor1_r8(boss + 0x5Du) == 2u ? 0x00010000u : 0x00008000u;
    sor1_w32(boss + 0x1Cu, speed);
    if (before != faces_left(boss)) {
        sor1_boss_stop(boss);
        (void)add8(boss + 0x67u, 1u);
        sor1_w8(boss + 0x68u, 0x0Au);
        sor1_boss_animation_face(boss, 0x30u);
        return;
    }
    /* Only the pixels are inverted: -0.5 for 0.5, but -2 for 1. */
    if (before) sor1_w32(boss + 0x1Cu, speed ^ 0xFFFF0000u);
    const uint32_t to = depth < 0x50u ? 0xFFFF8000u : depth < 0x60u ? 0u : 0x00008000u;
    sor1_w32(boss + 0x20u, sor1_r8(boss + 0x61u) != 0u ? 0u - to : to);
    if (sor1_r16(boss + 0x50u) >= 0xB0u) {
        boss_57_moves(boss);
        return;
    }
    sor1_w8(boss + 0x68u, 5u);
    (void)add8(boss + 0x30u, 1u);
    boss_57_animation(boss, before ? 0x26u : 0x24u);
}

/* @inside $017682 */
static void boss_57_state_2(uint32_t boss) {
    const uint8_t step = sor1_r8(boss + 0x67u) & 0x7Fu;
    const bool left = faces_left(boss);
    if (step < 3u) {
        if (add8(boss + 0x68u, 0xFFu) != 0u) {
            boss_57_moves(boss);
        } else if (step < 2u) {
            sor1_w8(boss + 0x68u, step == 0u ? 5u : 0x0Au);
            boss_57_next(boss, step == 0u ? 0x28u : 0x2Cu);
        } else { /* $0176E6 */
            sor1_boss_part_97(boss);
            sor1_sound_queue(0xB6u);
            sor1_w32(boss + 0x1Cu, left ? 0xFFFE0000u : 0x00020000u);
            const uint32_t depth = boss_57_depth_speed(boss);
            sor1_w32(boss + 0x20u, sor1_r8(boss + 0x61u) != 0u ? 0u - depth : depth);
            boss_57_next(boss, 4u);
        }
    } else if (step == 3u) { /* $017762 */
        if (left != (sor1_r8(boss + 0x60u) != 0u) && sor1_r16(boss + 0x50u) >= 0x50u) {
            sor1_w8(boss + 0x67u, 4u);
            sor1_w8(boss + 0x79u, 0x14u);
        }
        boss_57_faster(boss + 0x1Cu);
        if (sor1_r16(boss + 0x52u) >= 8u) boss_57_faster(boss + 0x20u);
        sor1_boss_move(boss);
    } else { /* $0177E2 */
        const int16_t x = s16(boss + 0x28u);
        if (add8(boss + 0x79u, 0xFFu) != 0u && x >= 0x50 && x < 0x1F0) {
            sor1_boss_move(boss);
            return;
        }
        sor1_w8(boss + 0x74u, 0u);
        sor1_w8(boss + 0x67u, 0u);
        sor1_w8(boss + 0x30u, 1u);
        boss_57_animation(boss, sor1_r16(boss + 8u) & 2u);
    }
}

/* @routine $00B3AE
 * The boss of type $57. */
void sor1_boss_57_step(uint32_t boss) {
    uint8_t touch;
    if (special_starts(boss) || all_thrown(boss)) return;
    sor1_w8(boss + 0x34u, 0u);
    const uint8_t state = sor1_r8(boss + 0x30u);
    if (state == 0u) { /* $01750A */
        sor1_w32(boss + 0x4Cu, sor1_r32(boss + 0x18u));
        sor1_boss_enter(boss);
        enters(boss, sor1_goes_for(boss), 0x02EF62u);
        sor1_w8(boss + 0x34u, 0u);
        return;
    }
    if (state >= 3u) {
        common_state(boss);
        return;
    }
    sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);
    uint32_t target = sor1_goes_for(boss);
    (void)clear_bit(boss + 0x4Bu, 1u);
    sor1_boss_distances(boss, target);
    if (struck(boss, &target, &touch)) return;
    if (state == 1u) boss_57_state_1(boss);
    else boss_57_state_2(boss);
}

/* --- type $58 ($00B3B4) --- */

/* @inside $015A64
 * Whether the handler ends here: nearer than $60, step 2. */
static bool boss_58_leaps(uint32_t boss) {
    if (sor1_r16(boss + 0x50u) >= 0x60u) return false;
    sor1_w8(boss + 0x78u, 0u);
    sor1_w8(boss + 0x67u, 2u);
    sor1_boss_animation_face(boss, 0x40u);
    return true;
}

/* @inside $015BE8
 * Whether the handler ends here: a target that cannot be hit (+$77), nearer than $90, with
 * the boss on the screen: step 3. */
static bool boss_58_retreats(uint32_t boss) {
    const int16_t x = s16(boss + 0x28u);
    if (sor1_r8(boss + 0x77u) == 0u || sor1_r16(boss + 0x50u) >= 0x90u || x <= 0x80 || x >= 0x1C0) return false;
    sor1_w8(boss + 0x78u, 0u);
    sor1_w8(boss + 0x67u, 3u);
    sor1_boss_animation_face(boss, 0x40u);
    return true;
}

/* @inside $015C72
 * Whether the handler ends here: a jump, step 2, at a target that faces it and is nearer
 * than $40, or than $70 on the boss's ground and going away from it (or, to the right of it,
 * standing still). */
static bool boss_58_jumps(uint32_t boss, uint32_t target) {
    const uint16_t x = sor1_r16(boss + 0x50u);
    const bool before = sor1_r8(boss + 0x60u) != 0u, goes_left = s16(target + 0x1Cu) < 0;
    if (x >= 0x40u && (sor1_r16(boss + 0x4Cu) != sor1_r16(target + 0x18u) || x >= 0x70u || before != goes_left)) return false;
    if (before == faces_left(target)) return false;
    sor1_w8(boss + 0x67u, 2u);
    sor1_w8(boss + 0x78u, 0u);
    sor1_w32(boss + 0x24u, 0xFFF60000u);
    sor1_speed_60(boss, 3u);
    sor1_boss_move(boss);
    sor1_sound_queue(0xA0u);
    sor1_boss_animation_face(boss, 0x44u);
    return true;
}

/* @inside $015B0A
 * On the ground again: state 1. */
static void boss_58_lands(uint32_t boss) {
    sor1_sound_queue(0xA1u);
    sor1_boss_stop(boss);
    sor1_w8(boss + 0x78u, 0u);
    sor1_w8(boss + 0x67u, 0u);
    sor1_w8(boss + 0x30u, 1u);
    sor1_boss_animation_face(boss, 0u);
}
/* @inside $015AF4 */
static void boss_58_falls(uint32_t boss) {
    if (on_ground(boss)) {
        boss_58_lands(boss);
        return;
    }
    sor1_w32(boss + 0x24u, sor1_r32(boss + 0x24u) + 0xC000u);
    sor1_boss_move(boss);
}
/* @inside $015ABA
 * A leap back. */
static void boss_58_leap(uint32_t boss) {
    const uint8_t frame = add8(boss + 0x78u, 1u);
    if (frame > 4u) {
        boss_58_falls(boss);
    } else if (frame == 4u) {
        sor1_w32(boss + 0x20u, sor1_r8(boss + 0x61u) != 0u ? 0xFFFF0000u : 0x00010000u);
        sor1_w32(boss + 0x24u, 0xFFF8C000u);
        sor1_speed_60_back(boss, 4u);
        sor1_sound_queue(0xA0u);
        sor1_boss_move(boss);
    }
}

/* @inside $015B5A
 * Take hold of the target: state 2, with the target put beside it. `frame` is where the
 * hold begins (+$78). */
static void boss_58_holds(uint32_t boss, uint32_t target, uint8_t frame) {
    const uint16_t x = sor1_r16(boss + 0x10u);
    const bool right = x >= sor1_r16(target + 0x10u), in_front = right != faces_left(target);
    const uint8_t how = in_front ? 2u : 3u;
    const uint16_t aside = in_front ? 0x2Cu : 0x18u;
    sor1_w8(boss + 0x78u, frame);
    sor1_w8(boss + 0x67u, 0u);
    (void)add8(boss + 0x30u, 1u);
    sor1_w16(boss + 0x72u, (uint16_t)target);
    sor1_w8(target + 0x7Du, how);
    sor1_w8(boss + 0x79u, how);
    sor1_w32(target + 0x14u, sor1_r32(boss + 0x14u));
    sor1_w32(target + 0x18u, sor1_r32(boss + 0x4Cu));
    sor1_left_d2 = (uint16_t)(right ? 0u - aside : aside);
    sor1_w16(target + 0x10u, (uint16_t)(x + sor1_left_d2));
    animation(boss, (uint16_t)((in_front ? 0x30u : 0x34u) | (right ? 2u : 0u)));
}

/* Change bit 1 of +$7B, which picks its ways; not for one of two. Whether it did. */
static bool boss_58_way(uint32_t boss, bool on) {
    if (sor1_r8(boss + 0x5Du) != 0u) return false;
    if (on) (void)set_bit(boss + 0x7Bu, 2u);
    else (void)clear_bit(boss + 0x7Bu, 2u);
    return true;
}

/* @inside $0159C2 */
static void boss_58_state_1(uint32_t boss, uint16_t above) {
    uint8_t touch;
    sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);
    uint32_t target = sor1_boss_choose(boss, above);
    sor1_boss_target_safe(boss, target);
    sor1_boss_face(boss, target);
    if (struck(boss, &target, &touch)) return;
    const uint8_t step = sor1_r8(boss + 0x67u);
    const bool safe = sor1_r8(boss + 0x77u) != 0u;
    if ((sor1_r8(boss + 0x7Bu) & 2u) == 0u) {
        const uint16_t x = sor1_r16(boss + 0x50u), depth = sor1_r16(boss + 0x52u);
        const bool animated = sor1_r16(boss + 8u) >= 4u;
        if (touch == 1u) sor1_w8(target + 0x7Cu, 0u);
        if (clear_bit(boss + 0x4Bu, 1u) && boss_58_way(boss, true)) return;
        if (!safe && step != 2u && depth < 0x20u && depth >= 0x10u && x < 0x70u) {
            sor1_w8(boss + 0x67u, 0u);
            (void)add8(boss + 0x30u, 1u);
            sor1_w8(boss + 0x78u, animated ? 9u : 0u);
            if (!animated) sor1_boss_animation_face(boss, 0x28u);
            return;
        }
        switch (step & 0x7Fu) {
        case 0: /* $015A7E */
            sor1_w8(boss + 0x74u, 0u);
            if (boss_58_leaps(boss)) return;
            if (add8(boss + 0x78u, 1u) >= 0x0Au) {
                sor1_w8(boss + 0x78u, 0u);
                sor1_w8(boss + 0x67u, 1u);
                sor1_boss_animation_face(boss, 4u);
            } else if (animated) {
                sor1_boss_animation_0(boss);
            }
            return;
        case 1: /* $015AAC */
            if (boss_58_leaps(boss)) return;
            sor1_speed_60(boss, 4u);
            sor1_speed_61(boss);
            sor1_boss_move(boss);
            return;
        default: /* 2; the original has no 3 here */
            boss_58_leap(boss);
            return;
        }
    }
    if (touch == 1u) { /* $015B32 */
        if (!safe && step != 3u && on_ground(boss)) {
            boss_58_holds(boss, target, 0u);
            return;
        }
        if (!safe && step != 3u && sor1_r16(boss + 0x4Cu) == sor1_r16(target + 0x18u)) {
            sor1_w32(boss + 0x18u, sor1_r32(boss + 0x4Cu));
            boss_58_holds(boss, target, 0xF8u);
            return;
        }
        sor1_w8(target + 0x7Cu, 0u);
    }
    switch (step & 0x7Fu) {
    case 0: /* $015C18 */
        if (clear_bit(boss + 0x4Bu, 1u) && boss_58_way(boss, false)) return;
        sor1_w8(boss + 0x74u, 0u);
        if (boss_58_retreats(boss) || boss_58_jumps(boss, target) || safe) return;
        sor1_w8(boss + 0x7Au, sor1_r8(boss + 0x7Au) ^ 1u);
        if ((sor1_r8(boss + 0x7Au) & 1u) == 0u && boss_58_way(boss, false)) return;
        sor1_w8(boss + 0x67u, 1u);
        sor1_boss_animation_face(boss, 4u);
        return;
    case 1: /* $015C60 */
        if (boss_58_retreats(boss) || boss_58_jumps(boss, target)) return;
        sor1_speed_60(boss, 2u);
        sor1_boss_depth_close(boss);
        sor1_boss_move(boss);
        return;
    case 2: /* $015CE0 */
        if (sor1_r8(boss + 0x0Du) == 2u) {
            if (sor1_r8(boss + 0x0Au) == 2u) add16(boss + 0x18u, 0xFFE4u);
            else if (sor1_r8(boss + 0x0Au) == 0x0Cu) add16(boss + 0x18u, 0x1Cu);
        }
        boss_58_falls(boss);
        return;
    default:
        boss_58_leap(boss);
        return;
    }
}

/* @inside $015E06
 * State 2 with the target in its hold: how, +$79, goes to the player's +$7D each frame. */
static void boss_58_hold(uint32_t boss, uint32_t target) {
    const uint8_t how = sor1_r8(boss + 0x79u), frame = add8(boss + 0x78u, 1u);
    sor1_w8(target + 0x7Du, how);
    if ((frame == 0x16u && how == 9u) || (frame == 0x2Eu && how == 4u)) {
        (void)boss_58_way(boss, false);
        boss_58_lands(boss);
    } else if (frame == 2u) {
        const uint8_t next = how == 2u ? 9u : 4u;
        sor1_w8(target + 0x7Du, next);
        sor1_w8(boss + 0x79u, next);
        sor1_boss_animation_face(boss, how == 2u ? 0x38u : 0x3Cu);
        sor1_sound_queue(0xD3u);
    }
}

/* @inside $015D0C
 * State 2: a hold, or a jump at the target. */
static void boss_58_state_2(uint32_t boss) {
    uint32_t target = object_at(boss + 0x72u);
    uint8_t touch;
    sor1_w8(boss + 0x37u, sor1_r8(boss + 0x37u) & 1u);
    sor1_w8(boss + 0x34u, sor1_r8(boss + 0x4Au));
    sor1_boss_target_safe(boss, target);
    sor1_boss_distances(boss, target);
    if (struck(boss, &target, &touch)) return;
    if ((sor1_r8(boss + 0x7Bu) & 2u) != 0u) {
        boss_58_hold(boss, target);
        return;
    }
    if (touch == 1u) sor1_w8(target + 0x7Du, 1u);
    const uint8_t frame = add8(boss + 0x78u, 1u);
    if (frame < 0x0Au) return;
    if (frame == 0x2Au) {
        sor1_boss_animation_0(boss);
    } else if (frame == 0x2Cu) {
        (void)boss_58_way(boss, true);
        sor1_w8(boss + 0x78u, 0u);
        state_1(boss);
    } else if (frame == 0x0Au) {
        sor1_sound_queue(0xA0u);
        sor1_w32(boss + 0x20u, (uint32_t)((int32_t)(sor1_r32(target + 0x14u) - sor1_r32(boss + 0x14u)) >> 4));
        sor1_w16(boss + 0x24u, 0xFFF6u);
        sor1_w32(boss + 0x1Cu, sor1_r8(boss + 0x60u) != 0u ? 0u - 0x0002AAAAu : 0x0002AAAAu);
        sor1_boss_animation_face(boss, 0x24u);
        sor1_boss_move(boss);
    } else {
        if (frame == 0x18u) sor1_sound_queue(0xD3u);
        if (frame == 0x14u) sor1_boss_animation_face(boss, 0x2Cu);
        sor1_left_d2 = sor1_r16(boss + 0x4Cu);
        if (!on_ground(boss)) {
            sor1_w32(boss + 0x24u, sor1_r32(boss + 0x24u) + 0xC000u);
            sor1_boss_move(boss);
        } else if (sor1_r32(boss + 0x24u) != 0u) {
            sor1_sound_queue(0xA1u);
            sor1_boss_stop(boss);
            sor1_boss_animation_face(boss, 0x28u);
        }
    }
}

/* @inside $0158EE
 * One of two (+$40), or the only one the second time, enters; else $FFFA5A is set. */
static void boss_58_state_0(uint32_t boss, uint16_t above) {
    sor1_w8(boss + 1u, 1u);
    if (sor1_r8(0xFFFA5Au) != 0u) return;
    (void)clear_bit(boss + 0x40u, 0x80u);
    if (sor1_r8(boss + 0x40u) == 0u && !set_bit(boss + 0x78u, 1u)) {
        sor1_w8(0xFFFA5Au, 1u);
        return;
    }
    sor1_w32(boss + 0x4Cu, sor1_r32(boss + 0x18u));
    sor1_boss_enter(boss);
    sor1_w16(boss + 0x64u, (uint16_t)sor1_boss_choose(boss, above));
    sor1_w8(boss + 0x7Bu, sor1_r8(boss + 0x5Du));
    sor1_w8(boss + 1u, 0x1Cu);
    sor1_boss_strength(boss);
    sor1_state_next(boss, 0x02DD70u, 0u, 0x2000u);
}

/* @routine $00B3B4
 * The boss of type $58. `above` is the D2 the object before it left: sor1_boss_choose()
 * takes its high byte for player 2's distance. */
void sor1_boss_58_step(uint32_t boss, uint16_t above) {
    sor1_w8(boss + 0x34u, 0u);
    if (special_starts(boss)) return;
    if (sor1_r8(0xFFFA53u) != 0u) above = 0u;
    if (all_thrown(boss)) return;
    switch (sor1_r8(boss + 0x30u)) {
    case 0:
        boss_58_state_0(boss, above);
        return;
    case 1:
        boss_58_state_1(boss, above);
        return;
    case 2:
        boss_58_state_2(boss);
        return;
    default:
        common_state(boss);
        return;
    }
}
