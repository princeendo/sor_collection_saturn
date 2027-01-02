/*
 * @mutant i <= last => i < last
 * @mutant bits >> 29 => bits >> 28
 * @mutant << 12 => << 13
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04A126) {
    (void)ref;
    sor3_letters_load_04A126(in->d[7]);
    return true;
}
