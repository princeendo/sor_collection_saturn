/*
 * $00F520 sor2_enemy_way16: the enemy in A2, its pick in D0.B. Its
 * callers read D0 (compared, as a long) and C, which it always clears;
 * work RAM is compared.
 *
 * The sweeps force no target (+$DC run out, both players out of play),
 * both picks, and move the enemy across its target in depth and across.
 *
 * @every 54
 * @sweep FFFC22 0 0 --set8 DC FF --set8 DD FF --set8 FFEF00 00 --set8 FFEF01 40 --set8 FFF000 00 --set8 FFF001 40 --setreg D0 1
 * @sweep FFFC22 0 0 --setreg D0 0
 * @sweep FFFC22 0 0 --setreg D0 3
 * @sweep 24 -24 24 --step 3 --max 32
 * @sweep 20 -48 48 --step 6 --max 32
 * @mutant s/        at = 0u;/        at = 2u;/
 * @mutant s/at = right ? 4u : 0x0Cu;/at = right ? 0x0Cu : 4u;/
 * @mutant s/} else if (t.dy <= NEAR_Y) {/} else if (t.dy < NEAR_Y) {/
 * @mutant s/at = t.dx <= NEAR_X ? 8u/at = t.dx < NEAR_X ? 8u/
 * @mutant s/(right ? 6u : 0x0Au)/(right ? 0x0Au : 6u)/
 * @mutant s/(right ? 2u : 0x0Eu)/(right ? 0x0Eu : 2u)/
 * @mutant s/+ (pick \& 1u)/+ (pick \& 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_enemy_way16(in->a[2], (uint8_t)in->d[0]) == ref->end.d[0] && (ref->end.sr & 1u) == 0u;
}

SOR2_PARITY_ENTRY(0x00F520u, call, "sor2_enemy_way16", 2u)
