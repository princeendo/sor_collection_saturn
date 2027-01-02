/*
 * @try FFE1DE.b=7F..80 FFE200.w=0..1 FFE600.w=0..1 A0+E.w=FFFE..FFFF
 * @try FFE1DE.b=FF FFE200.w=0 FFE300.w=0 FFE400.w=0 FFE500.w=0 FFE600.w=0..1 A0+DE.b=FE..FF A0+58.b=0
 * @try A0.l=FFFFEB80 FFE1DE.b=FF FFE200.w=0 FFE300.w=0 FFE400.w=0 FFE500.w=0..1 FFE600.w=0
 * @mutant 0x80u) == 0u => 0x80u) != 0u
 * @mutant 5u) == 0u => 4u) == 0u
 * @mutant & 0x7Fu => & 0x3Fu
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(02323C) {
    sor3_foe_freed_2323c(in->a[0]);
    return true;
}
