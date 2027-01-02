/*
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=FF..101 A2+0.l=FFFFFFFF
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=FF..101 A2+0.l=0..1
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=1FF..201 A2+0.l=FFFFFFFF
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=1FF..201 A2+0.l=0..1
 * @try FF8862.w=8000 FF8864.w=7FFF A1+0.w=FFFF
 * @try FF8862.w=8000 FF8864.w=7FFF A1+0.w=0
 * @try FF8862.w=300 FF8864.w=200 A1+0.w=250 A2+0.l=FFFF0000
 * @mutant <= (int16_t)first => < (int16_t)first
 * @mutant < (int16_t)last => <= (int16_t)last
 * @mutant <= 0) => < 0)
 * @mutant >= 0) => > 0)
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(0329E4) {
    sor3_way_ends(in->a[1], in->a[2]);
    return true;
}
