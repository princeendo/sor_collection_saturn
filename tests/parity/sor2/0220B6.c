/*
 * $0220B6 sor2_ending_caption_on: no inputs; the D1, D6, D7 and A6 it
 * sets are read by no caller. Work RAM and the port writes are compared.
 *
 * @from 131530
 * @every 1
 * @mutant s/void sor2_ending_caption_on(void) { sor2_ending_text_on(); }/void sor2_ending_caption_on(void) { sor2_ending_screen_on(); }/
 * @mutant s/void sor2_ending_caption_on(void) { sor2_ending_text_on(); }/void sor2_ending_caption_on(void) {}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_caption_on();
    return true;
}

SOR2_PARITY_ENTRY(0x0220B6u, call, "sor2_ending_caption_on", 0u)
