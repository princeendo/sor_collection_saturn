/*
 * $00F496 sor2_enemy_way8: the enemy in A2. Its callers read D0 (compared,
 * as a long) and C, which it always clears; work RAM is compared.
 *
 * The sweeps force no target (+$DC run out, both players out of play)
 * and move the enemy across its target in depth and across.
 *
 * @every 123
 * @sweep FFFC22 0 0 --set8 DC FF --set8 DD FF --set8 FFEF00 00 --set8 FFEF01 40 --set8 FFF000 00 --set8 FFF001 40
 * @sweep 24 -24 24 --step 3 --max 32
 * @sweep 20 -48 48 --step 6 --max 32
 * @mutant s/if (!t.found) return 4u;/if (!t.found) return 0u;/
 * @mutant s/if (t.dy <= NEAR_Y) return right ? 2u : 6u;/if (t.dy < NEAR_Y) return right ? 2u : 6u;/
 * @mutant s/if (t.dx <= NEAR_X) return 4u;/if (t.dx < NEAR_X) return 4u;/
 * @mutant s/return right ? 3u : 5u;/return right ? 5u : 3u;/
 * @mutant s/if (t.dx <= NEAR_X) return 0u;/if (t.dx <= 8u) return 0u;/
 * @mutant s/return right ? 1u : 7u;/return right ? 7u : 1u;/
 * @mutant s/if ((t.dirs \& 2u) != 0u) {$/if ((t.dirs \& 4u) != 0u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_enemy_way8(in->a[2]) == ref->end.d[0] && (ref->end.sr & 1u) == 0u;
}

SOR2_PARITY_ENTRY(0x00F496u, call, "sor2_enemy_way8", 2u)
