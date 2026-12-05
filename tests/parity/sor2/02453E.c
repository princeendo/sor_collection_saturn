/*
 * $02453E sor2_story_palette: no register inputs; its callers read no
 * register. Work RAM is compared.
 *
 * @every 1
 * @mutant s/STORY_PALETTE = 0x02454Au/STORY_PALETTE = 0x02454Cu/
 * @mutant s/{ sor2_load_palette(STORY_PALETTE); }/{}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_palette();
    return true;
}

SOR2_PARITY_ENTRY(0x02453Eu, call, "sor2_story_palette", 0u)
