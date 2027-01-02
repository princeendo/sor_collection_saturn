/*
 * @try FF8814.b=1 FF8806.b=0 FF8807.b=3..C8/11
 * @try FF8814.b=0..3 FF8806.b=0..1 FF8807.b=0..2
 * @try FF8814.b=1 FF8806.b=1E..20
 * @try FF8814.b=1 FF8806.b=0 FF8807.b=2 FFEB9E.b=0..FF/FF
 * @mutant state == 2u => state == 3u
 * @mutant step == 3u => step == 2u
 * @mutant 9u); => 8u);
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(036958) {
    sor3_colours_36958();
    return true;
}
