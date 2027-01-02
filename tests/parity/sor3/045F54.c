/*
 * No capture in the USA and Europe; Japan's calls show that nothing is read after it.
 *
 * @try from 04623A A1+1E.b=0..FF/FF A1+5A.b=0..FF/FF
 * @mutant 0x1Eu); => 0x1Cu);
 * @mutant 0x10Au => 0x10Bu
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(045F54) {
    (void)ref;
    sor3_screen_object_045F54(in->a[1]);
    return true;
}
