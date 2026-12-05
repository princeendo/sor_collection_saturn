/*
 * $023A48 sor2_story_copy_colours: the destination in A0. Its callers
 * read no register. Work RAM is compared.
 *
 * @every 1
 * @sweep FFEC5E 1 1 --poke FFEC7E 1
 * @mutant s/i < 15u; i++)/i < 14u; i++)/
 * @mutant s/STORY_COLOURS = 0x00A5E2u/STORY_COLOURS = 0x00A5E4u/
 * @mutant s/    sor2_w8(PALETTE_DIRTY, 0xFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_copy_colours(in->a[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x023A48u, call, "sor2_story_copy_colours", 0u)
