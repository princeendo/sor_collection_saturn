/*
 * $01BCB6 sor2_kind16_blink_out: the object in A2, from the state table
 * of kinds $16, $34 and $36 (the pass reads nothing it leaves); work RAM
 * is compared.
 *
 * @from 98850
 * @every 1
 * @sweep 72 0 0 --set8 72 00 --set8 73 00 --set8 49 FF
 * @sweep FFFC10 0 0 --or8 FFFC11 01
 * @mutant s/0x22u))/0x24u))/
 * @mutant s/(left \& 0x8000u) != 0u/(left \& 0x8000u) == 0u/
 * @mutant s/\^ 0x10u/^ 0x20u/
 * @mutant s/(sor2_r8(FRAME_COUNT) \& 1u) == 0u/(sor2_r8(FRAME_COUNT) \& 1u) != 0u/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_49, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind16_blink_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BCB6u, call, "sor2_kind16_blink_out", 2u)
