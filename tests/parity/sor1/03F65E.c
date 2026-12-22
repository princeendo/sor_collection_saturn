/*
 * $03F65E sor1_text_settings: the row D0. No result.
 *
 * @mutant s/row \* 8u, 8u/row * 6u, 8u/
 * @mutant s/0xFFFA33u, from\[1\]/0xFFFA33u, from[2]/
 * @mutant s/0xFFFA31u, from\[0\]/0xFFFA31u, from[3]/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_text_settings(in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x03F65Eu, call, "sor1_text_settings", 0u)
