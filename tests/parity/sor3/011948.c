/*
 * No result. Its one caller, $011938 (Europe has the same code, Japan neither), adds 2 to A1
 * and 1 to A0, which this row leaves as they were, and runs on into it once more. Then $011926
 * loads A0 and A1 anew the first time, and after the second its eight callers ($013D2C, $033B9E,
 * $033FE8, $034810, $0442C6, $0447F8, $047B32, $04AA0C) write D0 and D1 before they read them.
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=7226 FF88E0.b=0
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=8DD9..8DDA FF88E0.b=0..80/80
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=1000..4000/1000
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=4..6
 * @try from 0118F6 A0.l=FFFF88E0 A1.l=FFFFFF26 FFFF26.w=? FF88E0.b=? x16
 * @mutant sor3_r8(to) | =>
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(011948) {
    sor3_buttons_11948(in->a[0], in->a[1]);
    return true;
}
