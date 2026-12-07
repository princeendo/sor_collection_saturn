/*
 * $017E30 sor2_kind22_get_up: the enemy in A2, from kind $22's state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @route 1p-air
 * @from 163280
 * @every 1
 * @sweep 1E 0 0 --set8 1E 01
 * @sweep 48 0 0 --set8 49 B0
 * @sweep 48 0 0 --set8 49 B0 --set8 1E 01
 * @mutant s/OBJ_ANIM) ^ 1u)/OBJ_ANIM) ^ 0u)/
 * @mutant s/| 0x80u) \& ~0x30u)/| 0x80u) \& ~0x20u)/
 * @mutant s/OBJ_FLAGS_DE) \& ~0x01u)/OBJ_FLAGS_DE) \& ~0x00u)/
 * @mutant s/OBJ_FLAGS_49) \& ~0x80u)/OBJ_FLAGS_49) \& ~0x00u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_get_up(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017E30u, call, "sor2_kind22_get_up", 2u)
