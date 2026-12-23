/* Batch 66: an enemy's start. */
#include "sor1_game.h"

/* @routine $00937A
 * Make an enemy once it appears (sor1_appear()): what its type sets, its first state, and its
 * aim. False when it does not appear, or finds no player. */
bool sor1_enemy_start(uint32_t enemy) {
    uint16_t tile;
    if (!sor1_appear(enemy)) return false;
    const uint32_t animations = sor1_enemy_make(enemy, &tile);
    sor1_state_next_0(enemy, animations, tile);
    return sor1_aim(enemy);
}
