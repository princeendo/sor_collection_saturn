/*
 * $023A62 sor2_story_text_reset: no register inputs; its caller reads no
 * register. Work RAM and the version read are compared.
 *
 * @every 1
 * @device-reads
 * @sweep FF9000 1 1 --set8 FF9016 01 --set8 FF9020 01
 * @mutant s/overseas ? 0x00100000u : 0x00180000u/overseas ? 0x00180000u : 0x00100000u/
 * @mutant s/overseas ? 0x00020000u : 0x00030000u/overseas ? 0x00030000u : 0x00020000u/
 * @mutant s/    sor2_w32(SCROLL_Y, 0u);//
 * @mutant s/    sor2_w16(TEXT_LINE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_text_reset();
    return true;
}

SOR2_PARITY_ENTRY(0x023A62u, call, "sor2_story_text_reset", 0u)
