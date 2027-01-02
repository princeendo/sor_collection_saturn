/*
 * @try A0+A2.w=E300 A0+C0.w=0 A0+1E.b=0..1 A0+E.w=20..21
 * @try A0+A2.w=E300 A0+C0.w=1 FFE33C.w=FF85..FF87 FFE358.b=FF A0+58.b=FF A0+6F.b=5
 * @try A0+A2.w=E300 A0+C0.w=8000 FFE33C.w=0
 * @try A0+A2.w=E300 A0+C0.w=1 FFE33C.w=FF90 A0+58.b=0 A0+38.l=5
 * @mutant < 0xFF86u => <= 0xFF86u
 * @mutant & 1u) == 0u) return; => & 2u) == 0u) return;
 * @mutant 0x2Fu, 0u => 0x6Fu, 0u
 * @mutant 30u => 31u
 * @mutant 0xFFF8C400u => 0xFFF9C400u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(026C5C) {
    sor3_foe_thrown_far_26c5c(in->a[0]);
    return true;
}
