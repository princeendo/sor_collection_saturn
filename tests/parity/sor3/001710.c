/*
 * @try D0.w=0..3
 * @mutant += 6u) { => += 4u) {
 * @mutant to + 4u => to + 2u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(001710) {
    sor3_queue_add((uint16_t)in->d[0]);
    return true;
}
