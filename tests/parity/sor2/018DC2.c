/*
 * $018DC2 sor2_kind56_step_hit: the object in A2 and the dispatcher's
 * D3.B (for $004CBE). Its dispatcher reads no register it leaves; work
 * RAM is compared. Sound $0219 (the parts' first marking) and some hit
 * sounds read the Z80 bus; those captures replay and are compared since
 * 2026-12-07, and frame 3's path has mutants. $FFFC18's value matters only
 * when a part hits a player, which no capture shows.
 *
 * @from 17000
 * @every 2
 * @mutant s/sor2_w16(HIT_RULE, rule);//
 * @mutant s/step_spawn(self, 0x000Au, \&d3);/step_spawn(self, 0x0008u, \&d3);/
 * @mutant s/} else if (t <= 2u) {/} else if (t <= 1u) {/
 * @mutant s/} else if (t == 3u) {/} else if (t == 4u) {/
 * @mutant s/if (sor2_r16(self + OBJ_STEP) == 0u) return false;/if (sor2_r16(self + OBJ_STEP) == 1u) return false;/
 * @mutant /} else if (t == 3u) {/,/return;/s/flag_set(a, 0x10u);/flag_set(a, 0x20u);/
 * @mutant s/SOUND_PARTS = 0x0219u/SOUND_PARTS = 0x021Au/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind56_step_hit(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x018DC2u, call, "sor2_kind56_step_hit", 2u)
