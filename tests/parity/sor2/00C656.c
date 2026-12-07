/*
 * $00C656 sor2_player_weapon_throw: the player in A2, from the player's
 * state dispatcher ($00B4CC/$00B44E, tables at $00B4C4), which reads no
 * register it leaves.
 *
 * @route 2p-ms-air
 * @from 40300
 * @every 1
 * @sweep 1E 0 0 --or8 1E 01 --max 16
 * @sweep FFFC22 0 0 --set8 FFF71E 00 --set8 FFF79E 00 --set8 FFF81E 00 --set8 FFF89E 00 --set8 FFF91E 00 --set8 FFF99E 00 --max 32
 * @mutant s/THROW_X = 0xFFC40000u/THROW_X = 0xFFC50000u/
 * @mutant s/THROW_HEIGHT = 0xFFCC0000u/THROW_HEIGHT = 0xFFCD0000u/
 * @mutant s/THROW_STATE = 0x06u/THROW_STATE = 0x08u/
 * @mutant s/sor2_be16(row + 6)/sor2_be16(row + 4)/
 * @mutant s/!= 0u) {$/== 0u) {/
 * @mutant s/SOUND_THROW = 0x0424u/SOUND_THROW = 0x0425u/
 * @mutant s/set8(weapon + OBJ_ANIM_END, 0x10u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_weapon_throw(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C656u, call, "sor2_player_weapon_throw", 2u)
