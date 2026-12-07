/*
 * $0183D8 sor2_kind34_fade: enemy kind $22 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared. The one
 * capture at the fade's end (sound $0102) is reference unsupported, so
 * it is skipped (@unreplayable) and the end path has no check: a sweep
 * to step 8 is all reference unsupported.
 *
 * @every 1
 * @unreplayable
 * @from 42200
 * @sweep FFFC22 0 0 --set8 D0 FF --set8 D1 FF --max 32
 * @mutant s/OBJ_MOVE_D0, 0x0Au/OBJ_MOVE_D0, 0x0Bu/
 * @mutant s/if (step != 8u)/if (step != 7u)/
 * @mutant s/(7u - step)/(8u - step)/
 * @mutant s/FADE_COLOURS, 0x20u/FADE_COLOURS, 0x22u/
 * @mutant s/OBJ_MOVE_D2) + 1u/OBJ_MOVE_D2) + 2u/
 * @mutant s/if ((count \& 0x8000u) == 0u) return;/if ((count \& 0x8000u) != 0u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_fade(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0183D8u, call, "sor2_kind34_fade", 2u)
