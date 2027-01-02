/*
 * @try A0+74.l=0
 * @mutant object + 0x74u) => object + 0x78u)
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(030B06) {
    sor3_give_boxes(in->a[0]);
    return true;
}
