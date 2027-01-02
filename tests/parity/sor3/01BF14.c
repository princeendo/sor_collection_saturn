/*
 * @returns D2
 * @mutant << shift => << (shift - 1u)
 * @mutant (; (left & 0x8000u) == 0u => (; left != 0u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01BF14) {
    return sor3_foe_steps((int32_t)in->d[0], in->d[3], (uint16_t)in->d[4]) == ref->end.d[2];
}
