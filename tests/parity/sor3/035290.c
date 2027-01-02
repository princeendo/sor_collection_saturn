/*
 * @try FF8804.b=0..4 FF8805.b=0..8
 * @mutant step == 8u => step == 7u
 * @mutant frame == 3u => frame == 4u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(035290) {
    sor3_colours_35290();
    return true;
}
