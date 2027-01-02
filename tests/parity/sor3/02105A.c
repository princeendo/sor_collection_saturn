/*
 * No route ran it.
 * No result. Its one caller is the table of $01FE3C, which then jumps to $001C44; that writes D0,
 * A1 and D1 before it reads them, and this row changes nothing.
 * @try from 020EDE x1
 * @mutant { (void)object; } => { sor3_w8(object + 1u, 0xFFu); }
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02105A) {
    sor3_foe_2105a(in->a[0]);
    return true;
}
