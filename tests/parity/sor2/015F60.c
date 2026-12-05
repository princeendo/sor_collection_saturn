/*
 * $015F60 sor2_spark_place: the spark in A0, Electra in A2, its
 * X speed, height and animation in D0, D1, D2.W. Its caller $015F1A
 * reads none of them after; work RAM is compared.
 *
 * @every 1
 * @sweep 0E 0 1
 * @mutant s/anim = (uint16_t)(anim + 1u)/anim = (uint16_t)(anim + 2u)/
 * @mutant s/height += 0x00010000u/height += 0x00020000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_spark_place(in->a[0], in->a[2], in->d[0], in->d[1], (uint16_t)in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015F60u, call, "sor2_spark_place", 2u)
