/*
 * @mutant at < bytes => at <= bytes
 * @mutant at += 32u => at += 64u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(001084) {
    sor3_vdp_fill_001084(in->d[1], 128u);
    return true;
}
