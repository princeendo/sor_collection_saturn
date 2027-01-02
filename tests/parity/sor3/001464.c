/*
 * @dead FFF800 FFF9FF the code table of the last packed stream; the C has none (known_unknowns)
 * @mutant (dst + at) => (dst)
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(001464) {
    sor3_nemesis(in->a[0], in->a[4]);
    return true;
}
