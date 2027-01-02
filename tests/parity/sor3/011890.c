/*
 * Callers read: $0118C2, which takes D0 from the stack.
 * @try D0.l=FFFF..10001
 * @try D0.l=? A0+86.b=FE
 * @mutant sor3_r8(player + 0x86u) | 1u => 1u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011890) {
    sor3_points_add(in->a[0], in->d[0]);
    return true;
}
