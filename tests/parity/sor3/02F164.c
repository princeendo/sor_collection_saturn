/*
 * @returns C
 * @try A0+40.w=100 A2+40.w=FF..101 A0+F.b=0..1 A2+F.b=0..1
 * @try A0+40.w=8000 A2+40.w=7FFF..8001 A0+F.b=FE..FF A2+F.b=FE..FF
 * @mutant x != his && =>
 * @mutant right == (x < his) => right == (x > his)
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02F164) {
    return sor3_back_to_it_2f164(in->a[0], in->a[2]) == sor3_flag(ref, 'C');
}
