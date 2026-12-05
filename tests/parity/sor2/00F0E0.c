/*
 * $00F0E0 sor2_enemy_choose_move: the enemy in A2. Its callers read C
 * (compared) and no other flag or register it leaves; work RAM is
 * compared.
 *
 * The sweeps force each kind (its odds 100, the others 0) and none (all
 * odds 0, C set), and odds around the draw.
 *
 * @every 5
 * @sweep FFFC22 0 0 --set8 E0 64 --set8 E1 00 --set8 E2 00 --set8 E3 00 --set8 E4 00
 * @sweep FFFC22 0 0 --set8 E0 00 --set8 E1 64 --set8 E2 00 --set8 E3 00 --set8 E4 00
 * @sweep FFFC22 0 0 --set8 E0 00 --set8 E1 00 --set8 E2 64 --set8 E3 00 --set8 E4 00
 * @sweep FFFC22 0 0 --set8 E0 00 --set8 E1 00 --set8 E2 00 --set8 E3 64 --set8 E4 00
 * @sweep FFFC22 0 0 --set8 E0 00 --set8 E1 00 --set8 E2 00 --set8 E3 00 --set8 E4 64
 * @sweep FFFC22 0 0 --set8 E0 00 --set8 E1 00 --set8 E2 00 --set8 E3 00 --set8 E4 00
 * @sweep E0 0 9216 --step 1024 --set8 E1 14 --set8 E2 14 --set8 E3 14 --set8 E4 14 --max 32
 * @mutant s/kind < 5u; kind++)/kind < 4u; kind++)/
 * @mutant s/if (left < odds) break;/if (left <= odds) break;/
 * @mutant s/sor2_random_below(100u)/sor2_random_below(99u)/
 * @mutant s/draw(self, 0xE7u, 0xE6u)/draw(self, 0xE6u, 0xE7u)/
 * @mutant s/sor2_r8(self + 0xECu)/sor2_r8(self + 0xEDu)/
 * @mutant s/draw(self, 0xF0u, 0xEFu)/draw(self, 0xEFu, 0xF0u)/
 * @mutant s/sor2_random_below(2u)/sor2_random_below(3u)/
 * @mutant s/draw(self, 0xF5u, 0xF4u)/draw(self, 0xF4u, 0xF5u)/
 * @mutant s/        return true;/        return false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_enemy_choose_move(in->a[2]) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x00F0E0u, call, "sor2_enemy_choose_move", 2u)
