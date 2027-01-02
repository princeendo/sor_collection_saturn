/*
 * Callers read: $01199A, which takes D7. No route ran it.
 * @returns D7
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=7226 D7.l=0
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=8DD9..8DDA D7.l=12345680
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=1000..4000/1000
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=4..6
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=? D7.l=? x16
 * @mutant {13u, 5u, => {5u, 13u,
 * @mutant 12u, 14u, 2u => 14u, 12u, 2u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(0119BA) {
    return ref->end.d[7] == (in->d[7] | sor3_buttons_119ba(in->a[1]));
}
