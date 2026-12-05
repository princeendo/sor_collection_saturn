/*
 * $015FA6 sor2_spark_fly: the spark in A2, from the state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/rise + 0x1800u/rise + 0x1000u/
 * @mutant s/timer < 0x14u/timer < 0x13u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_spark_fly(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015FA6u, call, "sor2_spark_fly", 2u)
