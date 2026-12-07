/*
 * $0183D8 sor2_kind34_fade: enemy kind $22 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared. The fade's
 * end (sound $0102, whose driver path reads devices) replays now that
 * every device read is answered; a sweep sets the step +$D2 to 8 with
 * the count run out, and the end path has mutants.
 *
 * @every 1
 * @from 42200
 * @sweep FFFC22 0 0 --set8 D0 FF --set8 D1 FF --max 32
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 00 --set8 D2 00 --set8 D3 08 --max 32
 * @mutant s/OBJ_MOVE_D0, 0x0Au/OBJ_MOVE_D0, 0x0Bu/
 * @mutant s/if (step != 8u)/if (step != 7u)/
 * @mutant s/(7u - step)/(8u - step)/
 * @mutant s/FADE_COLOURS, 0x20u/FADE_COLOURS, 0x22u/
 * @mutant s/OBJ_MOVE_D2) + 1u/OBJ_MOVE_D2) + 2u/
 * @mutant s/if ((count \& 0x8000u) == 0u) return;/if ((count \& 0x8000u) != 0u) return;/
 * @mutant s/SOUND_FADED = 0x0102u/SOUND_FADED = 0x0103u/
 * @mutant /^void sor2_kind34_fade/,/^}/s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant /^void sor2_kind34_fade/,/^}/s/sor2_w16(self + OBJ_MOVE_D2, 0u);//
 * @mutant /^void sor2_kind34_fade/,/^}/s/| 0x80u));/| 0x40u));/
 * @mutant /^void sor2_kind34_fade/,/^}/s/\& ~0x01u));/\& ~0x02u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_fade(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0183D8u, call, "sor2_kind34_fade", 2u)
