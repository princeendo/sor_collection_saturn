/*
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=FF..101 A2+0.l=FFFFFFFF
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=FF..101 A2+0.l=0..1
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=1FF..201 A2+0.l=FFFFFFFF
 * @try FF8862.w=100 FF8864.w=200 A1+0.w=1FF..201 A2+0.l=0..1
 * @try FF8862.w=8000 FF8864.w=7FFF A1+0.w=FFFF
 * @try FF8862.w=8000 FF8864.w=7FFF A1+0.w=0
 * @try FF8862.w=300 FF8864.w=200 A1+0.w=250 A2+0.l=FFFF0000
 * @mutant speed, true => speed, false
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(032A36) {
    sor3_way_ends_both(in->a[1], in->a[2]);
    return true;
}
