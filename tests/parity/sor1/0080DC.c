/*
 * $0080DC sor1_byte_map_block: the block A1. No result.
 *
 * @mutant s/block + 10u/block + 8u/
 * @mutant s/sor1_be16(head + 4), sor1_be16(head + 6)/sor1_be16(head + 6), sor1_be16(head + 4)/
 * @mutant s/be16(head + 8)/be16(head + 6)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_byte_map_block(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0080DCu, call, "sor1_byte_map_block", 0u)
