/*
 * Callers read: A4, the record.
 * @returns A4
 * @try A0.w=E100..E700/100
 * @try A0.w=E000
 * @try A0.w=? x4
 * @mutant return sor3_part_record(part); => return sor3_part_record(part + 0x100u);
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(017DD0) {
    return sor3_part_record_17dd0(in->a[0]) == ref->end.a[4];
}
