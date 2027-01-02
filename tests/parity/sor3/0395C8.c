/*
 * @try FF8815.b=0..2 FF8806.b=FC..FF D4.l=? A0+1E.b=FF
 * @mutant time != 0xFFu => time != 0xFEu
 * @mutant sor3_w8(0xFF8815, 2u) => sor3_w8(0xFF8815, 1u)
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(0395C8) {
    sor3_thing_leave(in->a[0], in->d[4]);
    return true;
}
