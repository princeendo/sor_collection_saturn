/*
 * $015FEE sor2_spark_bounce: the spark in A2, from the state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/rise + 0x4000u/rise + 0x3000u/
 * @mutant s/>> 2))/>> 1))/
 * @mutant s/OBJ_TIMER, 0x1Eu/OBJ_TIMER, 0x1Fu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_spark_bounce(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015FEEu, call, "sor2_spark_bounce", 2u)
