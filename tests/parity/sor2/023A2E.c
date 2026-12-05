/*
 * $023A2E sor2_story_colours: no register inputs; its callers read no
 * register. Work RAM is compared.
 *
 * @every 1
 * @mutant s/STORY_PALETTE2 = 0x62u/STORY_PALETTE2 = 0x64u/
 * @mutant s/STORY_PALETTE1 = 0x42u/STORY_PALETTE1 = 0x40u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_colours();
    return true;
}

SOR2_PARITY_ENTRY(0x023A2Eu, call, "sor2_story_colours", 0u)
