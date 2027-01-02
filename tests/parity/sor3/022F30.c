/*
 * @try A0+58.b=EF..F0 A0+60.w=E000 FFE058.b=0..FF/FF
 * @mutant 0x10u) == 0u => 0x10u) != 0u
 * @mutant & 0xDFu => & 0xEFu
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022F30) {
    sor3_let_go_22f30(in->a[0]);
    return true;
}
