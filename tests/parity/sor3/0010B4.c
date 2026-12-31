/*
 * @mutant i < 8u => i < 7u
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(0010B4) {
    sor3_vdp_fill32(in->d[1]);
    return true;
}
