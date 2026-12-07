/*
 * $018E74 sor2_kind56_step_attack: the object in A2 and the dispatcher's
 * D3.B (for $004FB2). Its dispatcher reads no register it leaves; work
 * RAM is compared. Sound $0219 (the parts' first marking) and some hit
 * sounds poll the Z80 bus in the driver; those captures replay like the
 * rest, so the parts' first marking (frame 3) has a sweep and mutants.
 * The step's D3.W, which $004FB2 gets after a step, matters only as the
 * height of a frame with no attack box: no capture shows it.
 *
 * @from 41500
 * @every 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 1A --max 16
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 02 --max 16
 * @mutant s/step_spawn(self, 0x0008u, \&d3);/step_spawn(self, 0x000Au, \&d3);/
 * @mutant s/if (time != 0u) return false;/if (time != 1u) return false;/
 * @mutant s/if (t == 0x1Bu) {/if (t == 0x1Cu) {/
 * @mutant s/} else if (t <= 6u) {/} else if (t <= 5u) {/
 * @mutant s/} else if (t == 7u) {/} else if (t == 8u) {/
 * @mutant s/if ((sor2_r8(a + OBJ_FLAGS) \& 0x01u) == 0u) return;/if ((sor2_r8(a + OBJ_FLAGS) \& 0x02u) == 0u) return;/
 * @mutant s/if ((f \& 0x01u) != 0u) sor2_w8/if ((f \& 0x02u) != 0u) sor2_w8/
 * @mutant s/sor2_sound_request(SOUND_PARTS);/sor2_sound_request(0x021Au);/
 * @mutant s/} else if (t == 3u) {/} else if (t == 4u) {/
 * @mutant s/} else if (t <= 2u) {/} else if (t <= 1u) {/
 * @mutant /^void sor2_kind56_step_attack/,/^}/s/sor2_enemy_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind56_step_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x018E74u, call, "sor2_kind56_step_attack", 2u)
