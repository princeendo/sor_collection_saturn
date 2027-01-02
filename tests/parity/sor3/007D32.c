/*
 * @returns D7
 * @try FFFF32.b=0 FFFF33.b=0 D7.w=2000..2007 FFFB16.w=0..E/2
 * @try FFFF32.b=0 FFFF33.b=0 D7.w=2100..2700/100 FFFB16.w=0..E/2
 * @try FFFF32.b=0 FFFF33.b=0 D7.l=FFFFFFFF FFFB16.w=0..1
 * @try FFFF32.b=0 FFFF33.b=0 D7.w=DFFF FFFB16.w=2
 * @try FFFF32.b=0..1 FFFF33.b=0..1 D7.l=ABCD2102 FFFB16.w=4
 * @try FFFF32.b=80 FFFF33.b=80 D7.l=ABCD2102 FFFB16.w=4
 * @try FFFF32.b=0 FFFF33.b=0 D7.l=? FFFB16.w=? x8
 * @mutant 0xFFFF32 : 0xFFFF33 => 0xFFFF33 : 0xFFFF32
 * @mutant % 6u => % 5u
 * @mutant 0x0400u >> i => 0x0200u >> i
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(007D32) {
    return sor3_pad_choice(in->a[0], in->d[7]) == ref->end.d[7];
}
