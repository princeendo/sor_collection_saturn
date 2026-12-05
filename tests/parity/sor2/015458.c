/*
 * $015458 sor2_barbon_wait: Barbon in A2, from his state table (the
 * pass reads nothing it leaves); work RAM is compared. The sound $0211
 * takes the Z80 bus in the driver: those captures do not replay
 * (@unreplayable).
 * The break-out itself has no mutant (its sound does not replay);
 * the mutants check the tests that keep him waiting.
 *
 * @every 4
 * @unreplayable
 * @sweep 20 -64 64 --step 4 --max 64 --set8 FFFC3C 80
 * @mutant s/> 0x130) return/> 0x12F) return/
 * @mutant s/if (!t.found || t.dx > 0x58u) return;/if (!t.found) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015458u, call, "sor2_barbon_wait", 2u)
