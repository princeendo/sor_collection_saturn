/*
 * Callers read: $013F86, the kinds' handler, nothing.
 * @try A0+B2.w=E200 FFE200.w=25..27 FFE240.w=1234 A0+38.w=FFF0
 * @mutant 0x26u => 0x28u
 * @mutant QUEUE_SIZE, 2u => QUEUE_SIZE, 4u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(016208) {
    sor3_foe_16208(in->a[0]);
    return true;
}
