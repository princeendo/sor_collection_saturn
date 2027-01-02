/*
 * No result. Its one caller, $013F86 (Japan $014DD8), calls $017E00 and then $001C44 after any
 * state's routine; this row is one RTS and changes no register.
 * @try from 014202 x1
 * @mutant { (void)object; } => { sor3_w8(object + 1u, 0xFFu); }
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(0140D6) {
    sor3_foe_140d6(in->a[0]);
    return true;
}
