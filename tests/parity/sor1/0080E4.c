/*
 * $0080E4 sor1_byte_map_add: the cells A1, the command D0, the last column D1 and row D2,
 * the cell base D3. No result.
 *
 * @mutant s/++ + add)/++)/
 * @mutant s/command += 0x800000u/command += 0x400000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_byte_map_add(in->a[1], in->d[0], in->d[1] & 0xFFFFu, in->d[2] & 0xFFFFu, (uint16_t)in->d[3]);
    return true;
}

SOR1_PARITY_ENTRY(0x0080E4u, call, "sor1_byte_map_add", 0u)
