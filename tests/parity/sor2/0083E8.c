/*
 * $0083E8 sor2_end_life: the player in A2. Its callers read C, compared
 * here; work RAM and the port writes of $007E9C are compared.
 *
 * The sweeps force health -2 to 1 with one or two lives (a player with
 * none left goes to the game over, $00B988, which no route runs and no
 * replay can check).
 *
 * @every 1
 * @sweep 80 -2 1 --set8 80 00 --set8 81 00 --set8 82 00 --set8 83 01
 * @sweep 80 -1 0 --set8 80 00 --set8 81 00 --set8 82 00 --set8 83 02
 * @mutant s/OBJ_HEALTH) > 0) return SOR2_LIFE_KEPT;/OBJ_HEALTH) > 1) return SOR2_LIFE_KEPT;/
 * @mutant s/(int16_t)sor2_r16(self + OBJ_HEALTH) > 0)/(int16_t)sor2_r16(self + OBJ_HEALTH) >= 0)/
 * @mutant s/sor2_w8(ENTERING, 0xFFu);/sor2_w8(ENTERING, 0x7Fu);/
 * @mutant s/return SOR2_LIFE_USED;/return SOR2_LIFE_KEPT;/
 * @mutant s/OBJ_LIVES) - 1u);/OBJ_LIVES) - 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor2_end_life(in->a[2]) != SOR2_LIFE_KEPT) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x0083E8u, call, "sor2_end_life", 2u)
