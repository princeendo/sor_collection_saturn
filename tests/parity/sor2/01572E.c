/*
 * $01572E sor2_barbon_reel: Barbon in A2, from his state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/>= 0x12u/>= 0x14u/
 * @mutant s/0x00030000u/0x00020000u/
 * @mutant s/OBJ_SLIDE_ODDS)/OBJ_GRAB_ODDS)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_reel(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01572Eu, call, "sor2_barbon_reel", 2u)
