/*
 * @dead FFF800 FFF9FF the code table of the last packed stream; the C has none (known_unknowns)
 * @try D0.l=1..2F
 * @try D0.l=02000301
 * @mutant (set - 1u) => set
 * @mutant sets >>= 8 => sets >>= 4
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(00129A) {
    sor3_tile_sets(in->d[0]);
    return true;
}
