/*
 * $02449A sor2_story_text_clear: no register inputs; its callers read no
 * register. Work RAM is compared.
 *
 * @every 1
 * @sweep FF8918 0 0 --set8 FF8918 00 --set8 FF894E 00
 * @mutant s/TEXT_MAP_WORDS = 0x10Eu/TEXT_MAP_WORDS = 0x10Cu/
 * @mutant s/TEXT_SLOT_WORDS = 0x19u/TEXT_SLOT_WORDS = 0x18u/
 * @mutant s/TEXT_SLOTS = 0xFFFF891Cu/TEXT_SLOTS = 0xFFFF891Eu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_text_clear();
    return true;
}

SOR2_PARITY_ENTRY(0x02449Au, call, "sor2_story_text_clear", 0u)
