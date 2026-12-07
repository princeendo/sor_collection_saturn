/*
 * $0086EA sor2_stage_walk_out: the pad word in A0, the player in A2. Its
 * caller ($008626) reads no register it leaves; work RAM is compared.
 *
 * @every 1
 * @from 22400
 * @sweep 24 -2 2 --max 32
 * @sweep FFFC22 0 0 --set8 82 FF --max 16
 * @sweep 20 0 0 --set8 FFFCFC 00 --set8 20 01 --set8 21 E0 --max 16
 * @sweep 20 0 0 --set8 FFFCFC 01 --set8 20 01 --set8 21 E0 --max 16
 * @mutant s/if (y < WALK_Y)/if (y <= WALK_Y)/
 * @mutant s/} else if (y > WALK_Y) {/} else {/
 * @mutant s/< EDGE_X ||/<= EDGE_X ||/
 * @mutant s/sor2_w16(self + OBJ_X, OUT_X);//
 * @mutant s/(uint16_t)((n \& 3u) \* 2u)/(uint16_t)((n \& 7u) * 2u)/
 * @mutant s/sor2_w16(word, 0x0800u);//
 * @mutant s/| 0x40u/| 0x20u/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_49, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_stage_walk_out(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0086EAu, call, "sor2_stage_walk_out", 2u)
