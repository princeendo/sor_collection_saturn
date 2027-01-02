/*
 * @returns D0.w
 * @try FFEB80.w=0..1 FFEC00.w=8000 FFF180.w=0..1
 * @try FFF180.w=0..1 FFF200.w=5
 * @mutant 0x80u, 13u => 0x80u, 12u
 * @mutant 0xFFEB80u => 0xFFEB00u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(0223CC) {
    return sor3_parts_free_223cc() == (uint16_t)ref->end.d[0];
}
