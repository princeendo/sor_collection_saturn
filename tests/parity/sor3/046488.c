/*
 * @returns A1
 * @mutant list + 14u => list + 12u
 * @mutant entry + 10 => entry + 6
 * @mutant 0x3Cu, 0x40u => 0x3Cu, 0x41u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(046488) {
    return sor3_screen_object_046488(in->a[2], in->a[1]) == ref->end.a[1];
}
