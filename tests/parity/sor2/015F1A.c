/*
 * $015F1A sor2_spark_throw: Electra in A2, the spark's
 * speeds, animation, state and spin in D0-D5. Its callers write the
 * slot's +$3A through A0, which is compared.
 *
 * @every 1
 * @mutant s/SPARK_KIND = 0x10u/SPARK_KIND = 0x12u/
 * @mutant s/OBJ_FRAME_END, 0x1Cu/OBJ_FRAME_END, 0x1Du/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_slot_t s = sor2_spark_throw(in->a[2], in->d[0], in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3],
                                           in->d[4], in->d[5]);
    return s.obj == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x015F1Au, call, "sor2_spark_throw", 2u)
