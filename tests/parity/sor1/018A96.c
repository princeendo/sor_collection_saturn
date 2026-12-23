/*
 * $018A96 sor1_scores_send: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF11 65 --set8 FFFF12 43 --set8 FFFF13 21
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF11 65 --set8 FFFF12 43 --set8 FFFF13 21
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF11 65 --set8 FFFF12 43 --set8 FFFF13 21
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF11 65 --set8 FFFF12 43 --set8 FFFF13 21
 * @mutant s/1u) != 0u) sor1_score_send/3u) != 0u) sor1_score_send/
 * @mutant s/2u) != 0u) sor1_score_send/3u) != 0u) sor1_score_send/
 * @mutant s/sor1_score_send(true)/sor1_score_send(false)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_scores_send();
    return true;
}

SOR1_PARITY_ENTRY(0x018A96u, call, "sor1_scores_send", 0u)
