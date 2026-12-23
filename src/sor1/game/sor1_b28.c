/* Batch 28: bosses (their parts, their target, where they stand and their score), the end
 * of the enemies, bouncing and drifting objects. */
#include "sor1_game.h"

/* @routine $017238
 * Make `part` (A1) a part of a boss (A0): each names the other (+$6E), the target (+$64)
 * and +1 are set, and animation `offset` of `animations` starts. */
void sor1_part_join(uint32_t boss, uint32_t part, uint32_t animations, uint16_t offset) {
    sor1_w16(part + 0x6Eu, (uint16_t)boss);
    sor1_w16(boss + 0x6Eu, (uint16_t)part);
    sor1_w16(part + 0x64u, sor1_r16(boss + 0x64u));
    sor1_w8(part + 1u, 0x0Cu);
    sor1_animations_set(part, animations, offset);
}

/* @routine $017AF6
 * A boss's distances from `target` in X (+$50) and depth (+$52), and its sides (+$60,
 * +$61). */
void sor1_boss_distances(uint32_t boss, uint32_t target) {
    sor1_boss_x_to(boss, target);
    sor1_boss_depth_to(boss, target);
}

/* @routine $017B0C
 * The same, and turn the boss to the target (bit 1 of +9). */
void sor1_boss_face(uint32_t boss, uint32_t target) {
    sor1_boss_distances(boss, target);
    sor1_w8(boss + 9u, (uint8_t)((sor1_r8(boss + 9u) & 0xFDu) | (sor1_r8(boss + 0x60u) & 2u)));
}

/* @routine $017DFA
 * Put a boss beside `target` (sor1_boss_beside()), to its right, turned left, when the
 * target faces right, else to its left; at the target's depth and the height kept at +$4C. */
void sor1_boss_stand(uint32_t boss, uint32_t target, uint32_t table) {
    const uint32_t aside = sor1_boss_beside(boss, table);
    uint32_t x = sor1_r32(target + 0x10u);
    if ((sor1_r8(target + 9u) & 2u) == 0u) {
        sor1_w8(boss + 9u, sor1_r8(boss + 9u) | 2u);
        x += aside;
    } else {
        x -= aside;
    }
    sor1_w32(boss + 0x10u, x);
    sor1_w32(boss + 0x14u, sor1_r32(target + 0x14u));
    sor1_w32(boss + 0x18u, sor1_r32(boss + 0x4Cu));
}

/* @routine $016542
 * Add a boss's worth, by its type, to the score of the player at +$70. */
void sor1_boss_score(uint32_t boss) {
    const uint8_t entry = sor1_data(0x016564u + (uint8_t)(sor1_r8(boss) - 0x55u), 1u)[0];
    sor1_score_add_entry(sor1_r16(boss + 0x70u) == 0xB800u ? 0xFFFF0Cu : 0xFFFF14u, entry);
}

/* @routine $00949E
 * Beat every enemy that shows (+$E set, bit 0 of +1 and bit 7 of +$48 clear, not in state
 * 6): state 3 without strength, and bit 1 of +$37. Each player gets 5 in +$7D. The code from
 * $00950E is for a D1 that is not 0, which only $009494 passes: see sor1_enemies_throw(). */
void sor1_enemies_beat(void) {
    if (sor1_r8(0xFFB800u) != 0u) sor1_w8(0xFFB87Du, 5u);
    if (sor1_r8(0xFFB880u) != 0u) sor1_w8(0xFFB8FDu, 5u);
    sor1_w16(0xFFFB14u, 0x000Cu);
    for (uint32_t enemy = 0xFFB900u; enemy < 0xFFC900u; enemy += 0x80u) {
        const uint8_t type = sor1_r8(enemy);
        if (type == 0u || (sor1_r8(enemy + 1u) & 1u) != 0u || sor1_r16(enemy + 0x0Eu) == 0u) continue;
        if (sor1_not_enemy(type) || (sor1_r8(enemy + 0x48u) & 0x80u) != 0u || sor1_r8(enemy + 0x30u) == 6u) continue;
        sor1_w8(enemy + 0x37u, sor1_r8(enemy + 0x37u) | 2u);
        sor1_w16(enemy + 0x32u, 0xFFFFu);
        sor1_w16(enemy + 0x30u, 0x0300u);
    }
}

/* @routine $018804
 * Add score entry 1 to player 1's score, with the bonus's sound. */
void sor1_bonus_one(void) {
    sor1_score_add_entry(0xFFFF0Cu, 1u);
    sor1_bonus_sound();
}

/* @routine $016C60
 * A part (sor1_part_follow()) of the object at +$6E, cleared when that one leaves state 2. */
void sor1_part_step(uint32_t part) {
    const uint32_t of = sor1_r16(part + 0x6Eu);
    if (sor1_r8(of + 0x30u) == 2u) sor1_part_follow(part, of);
    else sor1_object_clear(part);
}

/* @routine $015878
 * As sor1_boss_animation_face(), but turned away from the target. */
void sor1_boss_animation_away(uint32_t boss, uint16_t offset) {
    const uint32_t table = 0x0158B4u + (uint32_t)(int32_t)((sor1_r8(boss) - 0x55) * 4);
    if (sor1_r8(boss + 0x60u) == 0u) offset |= 2u;
    sor1_animation_start(boss, sor1_be32(sor1_data(table, 4u)), offset);
}

/* @routine $016BC6
 * Leave a copy of a boss (type $99) where it is, in the first free object after it: its
 * +$78 is 3 when the boss has +$5D set, else 4 with two players or 5 with one. */
void sor1_boss_copy(uint32_t boss) {
    uint32_t copy = 0xFF0000u | (boss & 0xFFFFu);
    do {
        copy += 0x80u;
        if (sor1_r8(copy) == 0u) {
            sor1_w8(copy, 0x99u);
            sor1_w16(copy + 0x0Eu, 0x225Cu);
            sor1_animations_set(copy, 0x02E44Au, sor1_r16(boss + 8u));
            sor1_w8(copy + 0x0Au, sor1_r8(boss + 0x0Au));
            sor1_place_copy(boss, copy);
            sor1_w8(copy + 0x78u, sor1_r8(boss + 0x5Du) != 0u ? 3u : sor1_r8(0xFFFF18u) == 3u ? 4u : 5u);
            return;
        }
    } while (copy + 0x80u < 0xFFD180u);
}

/* @routine $00728A
 * An object that drifts for a random time (+$50): the first call (bit 0 of +$31) chooses it
 * and one of the eight speeds at $0072D2, and sets bit 2 of +1. Then $10 in +$50, state 5
 * and bit 2 cleared. */
void sor1_state_drift(uint32_t object) {
    const uint8_t flags = sor1_r8(object + 0x31u);
    if ((flags & 1u) == 0u) {
        sor1_w8(object + 0x31u, flags | 1u);
        const uint16_t random = sor1_random();
        sor1_w8(object + 0x50u, random & 0x1Fu);
        sor1_w32(object + 0x1Cu, (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(0x0072D2u + (random & 7u) * 2u, 2u)));
        sor1_w8(object + 1u, sor1_r8(object + 1u) | 4u);
    }
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x50u) - 1u);
    sor1_w8(object + 0x50u, left);
    if (left != 0u) {
        sor1_move(object);
        return;
    }
    sor1_w8(object + 0x50u, 0x10u);
    sor1_w8(object + 0x30u, 5u);
    sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFBu);
}

static uint16_t apart(uint16_t a, uint16_t b) {
    const uint16_t d = (uint16_t)(a - b);
    return (d & 0x8000u) != 0u ? (uint16_t)-d : d;
}

/* @routine $015946
 * The target of a boss (A1), and +$79 cleared: the player at +$64 when +$66 is set, else the
 * only one. Of two it is player 1 when neither can be hit (sor1_boss_target_safe()) and
 * player 2 when both can. When one of them can, it is the last choice (+$72, once +$74 says
 * there is one), or the nearer in X. For player 2's distance the original takes only the low
 * byte of the boss's X: the high one is that of `above`, the D2 its caller has. */
uint32_t sor1_boss_choose(uint32_t boss, uint16_t above) {
    const uint32_t one = 0xFFB800u, two = 0xFFB880u;
    sor1_w8(boss + 0x79u, 0u);
    if (sor1_r8(boss + 0x66u) != 0u) return 0xFF0000u | sor1_r16(boss + 0x64u);
    const uint8_t playing = sor1_r8(0xFFFF18u);
    uint32_t target = playing < 2u ? one : two;
    if (playing > 2u) {
        sor1_boss_target_safe(boss, one);
        const bool one_safe = sor1_r8(boss + 0x77u) != 0u;
        sor1_boss_target_safe(boss, two);
        const bool two_safe = sor1_r8(boss + 0x77u) != 0u;
        if (one_safe != two_safe) {
            if (sor1_r8(boss + 0x74u) != 0u) return 0xFF0000u | sor1_r16(boss + 0x72u);
            const uint16_t x = sor1_r16(boss + 0x10u);
            const uint16_t to_one = apart(x, sor1_r16(one + 0x10u));
            const uint16_t to_two = apart((uint16_t)((above & 0xFF00u) | (x & 0xFFu)), sor1_r16(two + 0x10u));
            sor1_left_d2 = to_two;
            target = to_two >= to_one ? one : two;
        } else if (one_safe) {
            target = one;
        }
    }
    sor1_w16(boss + 0x72u, (uint16_t)target);
    sor1_w8(boss + 0x74u, 1u);
    return target;
}

/* @routine $00B384
 * A jump to $012F14: an object of stage 8 that waits (state +$30, from 1) for bit 0 of +$58,
 * then 13 calls and 30 more, and shakes the screen (sor1_shake_start()). States 4 and 5 show
 * the next frame for 20 calls; none of these goes there. A state past 5 has no place in the
 * table at $012F1C. */
void sor1_shaker(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        sor1_w32(object + 4u, 0x0003468Au);
        sor1_tile_animation(object, 0x2130u, 0x26u);
        sor1_w8(object + 0x30u, 1u);
        return;
    }
    if (state == 1u) {
        const uint8_t flags = sor1_r8(object + 0x58u);
        if ((flags & 1u) == 0u) return;
        sor1_w8(object + 0x58u, flags & 0xFEu);
        sor1_w8(object + 1u, sor1_r8(object + 1u) | 4u);
        sor1_w16(object + 0x54u, 0x0Du);
        sor1_w8(object + 0x30u, 2u);
        return;
    }
    if (state == 4u) {
        sor1_w16(object + 0x54u, 0x14u);
        sor1_w8(object + 0x0Au, sor1_r8(object + 0x0Au) + 1u);
        sor1_w8(object + 0x30u, 5u);
    }
    const uint16_t left = (uint16_t)(sor1_r16(object + 0x54u) - 1u);
    sor1_w16(object + 0x54u, left);
    if (left != 0u) return;
    if (state == 2u) {
        sor1_w16(object + 0x54u, 0x1Eu);
        sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFBu);
        sor1_w8(object + 0x30u, 3u);
        return;
    }
    if (state == 3u) sor1_shake_start();
    sor1_w8(object + 0x0Au, 0u);
    sor1_w8(object + 0x30u, 1u);
}

/* @routine $014214
 * Move a bouncing object, with +$62 as its gravity; the floor is at height $A0, and each
 * bounce halves the speed. It stops in depth (+$20) at screen line $80 or above. True, and
 * not moved, when it is off the picture or too slow to bounce. */
bool sor1_bounce_floor(uint32_t object) {
    if (!sor1_on_screen(object)) return true;
    if ((int16_t)sor1_r16(object + 0x2Cu) <= 0x80) sor1_w32(object + 0x20u, 0u);
    uint32_t speed = sor1_r32(object + 0x24u);
    if ((int16_t)sor1_r16(object + 0x18u) >= 0xA0) {
        sor1_w32(object + 0x18u, 0x00A00000u);
        if ((int32_t)speed < 0x00010000) return true;
        speed = 0u - (speed >> 1);
    }
    sor1_w32(object + 0x24u, speed + sor1_r32(object + 0x62u));
    sor1_move(object);
    return false;
}
