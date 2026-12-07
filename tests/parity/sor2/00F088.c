/*
 * $00F088 sor2_enemy_wander: the enemy in A2 (jumped to from the enemy
 * walk states, so the dispatcher is its caller and reads no register it
 * leaves); work RAM is compared.
 *
 * The sweeps move the enemy's X +$20 across and past the screen, for the
 * walks in from either side and both facings; the second, a pixel a
 * step, reaches the middle ($A0) exactly.
 *
 * @route continue-gameover
 * @from 6700
 * @every 1
 * @sweep 20 -1024 1024 --step 64
 * @sweep 20 -320 320 --max 4
 * @mutant s/x > SCREEN_MIDDLE ? 0u : 1u/x >= SCREEN_MIDDLE ? 0u : 1u/
 * @mutant s/if (x < 0) {/if (x < 1) {/
 * @mutant s/x > SCREEN_RIGHT/x >= SCREEN_RIGHT/
 * @mutant s/OBJ_MOVE_D2, 2u)/OBJ_MOVE_D2, 3u)/
 * @mutant s/OBJ_MOVE_D2, 6u)/OBJ_MOVE_D2, 5u)/
 * @mutant s/STAND_ODDS = 0xA0u/STAND_ODDS = 0x90u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_wander(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F088u, call, "sor2_enemy_wander", 2u)
