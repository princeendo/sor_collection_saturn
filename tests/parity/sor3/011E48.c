/*
 * Callers read: $023068, $026252, $02BB52, $048E40 and $0495EA, nothing of it: D0, A0 and A2 are put back.
 * @try A2+1F.b=0..3
 * @mutant { sor3_thing_start_11e8a(thing); => { (void)thing;
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011E48) {
    sor3_thing_start_11e48(in->a[2]);
    return true;
}
