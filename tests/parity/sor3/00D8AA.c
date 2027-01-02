/*
 * @try A0+E.w=8D..90 A0+C2.w=0..3E/2 A0+F.b=8E..8F
 * @try A0+E.w=8E..8F A0+C2.w=0..60/2
 * @try A0+E.w=8E..8F A0+C2.w=10 A0+50.l=? A0+54.l=?
 * @mutant ? along : -along => ? -along : along
 * @mutant along < 0 => along <= 0
 * @mutant gain[1] => gain[0]
 * @mutant 0x47u => 0x46u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00D8AA) {
    (void)ref;
    sor3_player_d8aa(in->a[0]);
    return true;
}
