/*
 * $0053EA sor2_depth_overlap: $0053EA: objects in A2 and A3; its
 * callers test C, compared here.
 *
 * @every 240
 * @sweep 24 -96 96
 * @sweep 6A -32 32
 * @sweep 24 -96 96 --poke 6A 16
 * @mutant s/(int16_t)d <= (int16_t)limit/(int16_t)d < (int16_t)limit/
 * @mutant s/if ((d \& 0x8000u) != 0u)/if (0)/
 * @mutant s/(uint16_t)(a_half \* 2u)/a_half/
 * @mutant s/sor2_r16(b + OBJ_DEPTH) - b_half/sor2_r16(b + OBJ_DEPTH) + b_half/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_depth_overlap(in->a[2], in->a[3]) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x0053EAu, call, "sor2_depth_overlap", 2u)
