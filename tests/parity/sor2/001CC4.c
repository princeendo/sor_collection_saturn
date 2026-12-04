/*
 * $001CC4 sor2_draw_lives: the player in A2. Its callers read none of the
 * registers it leaves; work RAM and the port writes are compared.
 *
 * @every 1
 * @sweep 82 -2 12 --max 32
 * @mutant s/if (lives > 9u) lives = 9u;/if (lives > 8u) lives = 8u;/
 * @mutant s/0x001A0000u/0x00180000u/
 * @mutant s/sor2_draw_panel(self, 0x87D187D9u)/sor2_draw_panel(self, 0x87D187DAu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_lives(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x001CC4u, call, "sor2_draw_lives", 2u)
