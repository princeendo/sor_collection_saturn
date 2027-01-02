/*
 * No route ran it. Its caller $01FE3C (by its table of states) reads nothing of it.
 * @try from 020D04 A0+D0.w=0..3 A0+E.w=30..31
 * @try from 020D04 A0+D0.w=FFFF A0+48.l=12345678 A0+4C.l=9ABCDEF0
 * @mutant left == 0u => (left & 0x8000u) != 0u
 * @mutant 0xFFF00000u => 0xFFF10000u
 * @mutant object + 0x54u => object + 0x50u
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(020DC8) {
    sor3_foe_drops_in_20dc8(in->a[0]);
    return true;
}
