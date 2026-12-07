/*
 * $015458 sor2_barbon_wait: Barbon in A2, from his state table (the
 * pass reads nothing it leaves); work RAM is compared. The break-out's
 * sound $0211 polls the Z80 bus in the driver; those captures replay
 * like the rest, so the break-out has mutants, and a sweep sets
 * $FFFC3C below $8000 to force it, with +$CE and +$D0 set (the route's
 * are 0) so their clearing is checked.
 *
 * @every 4
 * @sweep 20 -64 64 --step 4 --max 64 --set8 FFFC3C 80
 * @sweep FFFC22 0 0 --set8 FFFC3C 00 --set8 CE 00 --set8 CF 05 --set8 D0 00 --set8 D1 05 --max 16
 * @mutant s/> 0x130) return/> 0x12F) return/
 * @mutant s/if (!t.found || t.dx > 0x58u) return;/if (!t.found) return;/
 * @mutant s/sor2_r16(0xFFFFFC3Cu) >= 0x8000u/sor2_r16(0xFFFFFC3Cu) >= 0x0000u/
 * @mutant /^void sor2_barbon_wait/,/^}/s/set_anim(self, 6u);/set_anim(self, 8u);/
 * @mutant /^void sor2_barbon_wait/,/^}/s/sor2_w16(self + OBJ_STATE, 0x26u);/sor2_w16(self + OBJ_STATE, 0x28u);/
 * @mutant /^void sor2_barbon_wait/,/^}/s/sor2_w16(self + OBJ_MOVE, 0u);//
 * @mutant /^void sor2_barbon_wait/,/^}/s/sor2_w16(self + OBJ_MOVE_D0, 0u);//
 * @mutant s/sor2_sound_request(0x0211u);/sor2_sound_request(0x0212u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015458u, call, "sor2_barbon_wait", 2u)
