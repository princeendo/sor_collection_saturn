/*
 * @try D0.w=0..3
 * @try D0.w=17
 * @try D0.w=7880..78FB/7B
 * @try D0.w=4A..78/2E
 * @mutant n = (int16_t) => n = (uint16_t)
 * @mutant n = (int16_t) => n = (uint8_t)
 * @mutant += 6u) { => += 4u) {
 * @mutant to + 4u => to + 2u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(001710) {
    sor3_queue_add((uint16_t)in->d[0]);
    return true;
}
