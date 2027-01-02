/*
 * Japan only: $0460C8 and $046186 call it, behind $0020CE for the half of its bytes.
 * @try D1.l=? x4
 * @mutant at < bytes => at <= bytes
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(JP0020EE) {
    sor3_vdp_fill_001084(in->d[1], 64u);
    return true;
}
