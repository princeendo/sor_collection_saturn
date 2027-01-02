/*
 * @try FF8890.l=17FFFFF..1800000 FF8898.l=0..1 FF8815.b=0..3
 * @try FF8890.w=17F FF8898.l=FF00..20000/10F00 FF8815.b=2..3
 * @try FF8890.w=8000 FF8898.w=1 FF8815.b=3
 * @try FF8890.w=17F FF8898.w=7FFF FF8815.b=3
 * @try FF8890.l=5400000..5410000/10000 FF8898.l=FFFF0000..FFFFFFFF/FFFF FF8815.b=0..3
 * @try FF8890.l=5420000 FF8898.l=FFFE0000..FFFF0000/10000 FF8815.b=0..3
 * @try FF8890.w=7FFF FF8898.w=8002 FF8815.b=2..3
 * @try FF8890.w=7FFF FF8898.w=1 FF8815.b=2..3
 * @mutant now < 0x180 => now <= 0x180
 * @mutant then >= 0x180 => then > 0x180
 * @mutant now > 0x540 => now >= 0x540
 * @mutant then <= 0x540 => then < 0x540
 * @mutant way != 1u => way != 0u
 * @mutant 3u) sor3_w16(BOUND_LEFT => 2u) sor3_w16(BOUND_LEFT
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03DDC8) {
    (void)in, (void)ref;
    sor3_stage_bounds_03DDC8();
    return true;
}
