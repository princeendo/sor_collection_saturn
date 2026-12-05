/*
 * $00F5B2 sor2_enemy_stand_off: the enemy in A2, the base in D0.W. Its
 * callers read C and, when it is clear, D0.W (both compared); work RAM
 * is compared.
 *
 * The sweeps force no target (+$DC run out, both players out of play)
 * and move the enemy across in steps of 1, through the distance it
 * keeps.
 *
 * @every 28
 * @sweep FFFC22 0 0 --set8 DC FF --set8 DD FF --set8 FFEF00 00 --set8 FFEF01 40 --set8 FFF000 00 --set8 FFF001 40
 * @sweep 20 -40 40 --max 32
 * @mutant s/- 0x14u + base)/- 0x12u + base)/
 * @mutant s/>> 5) - 0x14u/>> 4) - 0x14u/
 * @mutant s/if (gap <= 3u)/if (gap <= 2u)/
 * @mutant s/if (t.dist == d) return/if (t.dist == d + 1u) return/
 * @mutant s/{true, right ? 6u : 2u}/{true, right ? 2u : 6u}/
 * @mutant s/return (sor2_stand_off_t){true, right ? 2u : 6u};/return (sor2_stand_off_t){true, right ? 6u : 2u};/
 * @mutant s/    sor2_w16(self + OBJ_MOVE_D6, f3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_stand_off_t r = sor2_enemy_stand_off(in->a[2], (uint16_t)in->d[0]);
    if (r.found != ((ref->end.sr & 1u) == 0u)) return false;
    return !r.found || r.way == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x00F5B2u, call, "sor2_enemy_stand_off", 2u)
