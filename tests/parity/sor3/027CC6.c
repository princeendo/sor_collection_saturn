/*
 * No route ran it. Row $027C8E, its only caller in the USA, and the three in Japan read nothing.
 * @try from 027A0A A0+40.w=100 FFF710.w=100..101 A0+50.l=0
 * @try from 027A0A A0+40.w=100 FFF710.w=14F..151 A0+50.l=FFFF0000
 * @try from 027A0A A0+40.w=290 FFF710.w=FF..101 A0+50.l=0
 * @try from 027A0A A0+40.w=100 FFF710.w=150..151 A0+50.l=1
 * @try from 027A0A A0+40.w=290 FFF710.w=FF..100 A0+50.l=80000000
 * @try from 027A0A A0+40.w=8000 FFF710.w=0 A0+50.l=FFFF0000
 * @mutant x > 0xFFB0u => x >= 0xFFB0u
 * @mutant x < 0x190u) return => x <= 0x190u) return
 * @mutant ? 0xFFB0u : 0x190u => ? 0xFFB1u : 0x190u
 * @mutant 0xFFB0u : 0x190u => 0xFFB0u : 0x191u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(027CC6) {
    return sor3_flown_out_27cc6(in->a[0]) == sor3_spec_dropped();
}
