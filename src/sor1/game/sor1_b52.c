/* Batch 52: the parts and copies bosses make, where one stands behind its target, and the
 * starts of two dashes. */
#include "sor1_game.h"

/* @routine $015888
 * sor1_boss_animation_face() for animation 0. */
void sor1_boss_animation_0(uint32_t boss) { sor1_boss_animation_face(boss, 0u); }

/* @routine $017E22
 * Put a boss beside `target` as sor1_boss_stand() does, but the table's distance is added, and
 * the boss turned left, when the target faces left; else it is taken off. A negative one, as in
 * the tables $017DB0 and $017E90, puts the boss in front of the target. */
void sor1_boss_stand_behind(uint32_t boss, uint32_t target, uint32_t table) {
    const uint32_t aside = sor1_boss_beside(boss, table);
    uint32_t x = sor1_r32(target + 0x10u);
    if ((sor1_r8(target + 9u) & 2u) != 0u) {
        sor1_w8(boss + 9u, sor1_r8(boss + 9u) | 2u);
        x += aside;
    } else {
        x -= aside;
    }
    sor1_w32(boss + 0x10u, x);
    sor1_w32(boss + 0x14u, sor1_r32(target + 0x14u));
    sor1_w32(boss + 0x18u, sor1_r32(boss + 0x4Cu));
}

/* The first free object after a boss, below $FFD180; without one, false and the address
 * after the last. */
static bool free_after(uint32_t boss, uint32_t *part) {
    for (*part = (0xFF0000u | (boss & 0xFFFFu)) + 0x80u;; *part += 0x80u) {
        if (sor1_r8(*part) == 0u) return true;
        if (*part + 0x80u >= 0xFFD180u) break;
    }
    *part += 0x80u;
    return false;
}

/* @routine $016C2E
 * Make a boss's part of type $98 (sor1_part_step()), in the first free object after it. */
void sor1_boss_part_98(uint32_t boss) {
    uint32_t part;
    if (!free_after(boss, &part)) return;
    sor1_w8(part, 0x98u);
    sor1_w16(part + 0x0Eu, 0x225Cu);
    sor1_part_join(boss, part, 0x02E44Au, 0x24u);
    sor1_part_follow(part, boss);
}

/* @routine $016C24
 * A boss's copy (sor1_boss_copy()): it goes when the count at +$78 ends. */
void sor1_boss_copy_step(uint32_t copy) {
    const uint8_t left = (uint8_t)(sor1_r8(copy + 0x78u) - 1u);
    sor1_w8(copy + 0x78u, left);
    if (left == 0u) sor1_object_clear(copy);
}

/* @routine $01781E
 * Make a boss's part of type $97, with the boss's +$4A in +$34. */
void sor1_boss_part_97(uint32_t boss) {
    uint32_t part;
    if (!free_after(boss, &part)) return;
    sor1_w8(part + 0x34u, sor1_r8(boss + 0x4Au));
    sor1_w8(part, 0x97u);
    sor1_w16(part + 0x0Eu, 0x025Cu);
    sor1_part_join(boss, part, 0x02EF62u, 0x38u);
    sor1_part_before(part, boss);
}

/* @routine $017206
 * Make a boss's part of type $96, with the boss's +$4A in +$34 and its ground, +$4C.
 * Returns where the search ended (A1), the part or the address after the last object: the
 * caller takes it for its target. */
uint32_t sor1_boss_part_96(uint32_t boss) {
    uint32_t part;
    if (!free_after(boss, &part)) return part;
    sor1_w8(part + 0x34u, sor1_r8(boss + 0x4Au));
    sor1_w32(part + 0x4Cu, sor1_r32(boss + 0x4Cu));
    sor1_w8(part, 0x96u);
    sor1_w16(part + 0x0Eu, 0x225Cu);
    sor1_part_join(boss, part, 0x02E8B4u, 0x38u);
    return part;
}

/* @routine $01573C
 * Start animation 6 of an object and 2 of the one it goes with (+$50), which gets state 1,
 * bits 2 and 3 of +1 and a place by pair 0 (sor1_other_with()). */
void sor1_both_start(uint32_t object) {
    sor1_both_animation(object, 0x225Cu, 6u);
    const uint32_t other = sor1_r16(object + 0x50u);
    sor1_w8(other + 1u, (uint8_t)((sor1_r8(other + 1u) & 0xFEu) | 0x0Cu));
    sor1_tile_animation(other, 0x225Cu, 2u);
    sor1_w8(other + 0x30u, 1u);
    sor1_other_with(object, 0u);
}

/* @routine $01577C
 * The same, and go toward the player at 6 pixels a frame. */
void sor1_both_dash(uint32_t object) {
    sor1_both_start(object);
    sor1_w32(object + 0x20u, 0x00060000u);
    sor1_w32(object + 0x1Cu, 0x00060000u);
    sor1_both_toward(object);
}

/* @routine $014072
 * Send an object toward the player it aims at, at 8 pixels a frame, turned to it, with
 * animation 0 and bits 2 and 3 of +1. */
void sor1_dash(uint32_t object) {
    sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x0Cu);
    sor1_w32(object + 0x1Cu, 0x00080000u);
    sor1_w32(object + 0x20u, 0x00080000u);
    sor1_toward(object);
    sor1_tile_animation(object, 0x225Cu, 0u);
    sor1_aim_turn(object);
}

/* @routine $01406E
 * Aim first (sor1_aim_word()). */
void sor1_aim_dash(uint32_t object) {
    sor1_aim_word(object);
    sor1_dash(object);
}
