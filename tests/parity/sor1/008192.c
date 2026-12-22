/*
 * $008192 sor1_nemesis_vdp: the stream A0. No result. The code table is left out (D-141).
 *
 * @dead $FFF600 $FFF7FF
 * @mutant s/i < size; i += 4u) sor1_dev/i + 4u < size; i += 4u) sor1_dev/
 * @mutant s/sor1_be32(from + i)/sor1_be32(from)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_nemesis_vdp(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x008192u, call, "sor1_nemesis_vdp", 0u)
