/*
 * Where it goes on, it has changed D6 only, whose low byte is +$58; no caller reads it before setting it
 * ($0097C2 is reached only behind $009706). Where it does not, the caller's caller goes on.
 * @try A0+58.b=0..F0/10 A0+5E.w=E200 A0+60.w=E200
 * @try A0+58.b=10 A0+60.w=E200 A0+E.w=0..1 FFE20E.w=6..7 A0+C.w=E FFE20C.w=14..16/2
 * @try A0+58.b=10 A0+60.w=E200 A0+E.w=20..21 FFE20E.w=6..7 A0+C.w=10 FFE20C.w=16 A0+6F.b=FF
 * @try A0+58.b=10 A0+60.w=E200 A0+E.w=20..21 FFE20E.w=6..7 A0+C.w=3E..42/2 A0+1E.b=0
 * @try A0+58.b=20 A0+5E.w=E200 A0+E.w=20..21 FFE20E.w=6..7 A0+C.w=C..E/2 A0+50.w=123 A0+54.w=456
 * @try A0+58.b=20 A0+5E.w=E200 A0+E.w=0..1 FFE20E.w=0..1 A0+C.w=0..A/2
 * @try A0+58.b=20 A0+5E.w=E200 A0+E.w=0..1 FFE20E.w=0 A0+C.w=10..2E/2
 * @try A0+58.b=20 A0+5E.w=E200 A0+E.w=0..1 FFE20E.w=0 A0+C.w=30..4C/2
 * @try A0+58.b=20 A0+5E.w=E200 A0+E.w=0..1 FFE20E.w=1 A0+C.w=30..4C/2
 * @mutant kind < 0x0Eu => kind <= 0x0Eu
 * @mutant kind == 0x40u => kind == 0x42u
 * @mutant if (before) sor3_w16 => sor3_w16
 * @mutant + 0x44u) + 1u => + 0x44u) + 2u
 * @mutant 0x0Au, 9338u => 0x0Au, 9337u
 * @mutant 0x1Au : 0x1Cu => 0x1Cu : 0x1Au
 * @mutant == 0x16u) { => == 0x14u) {
 * @mutant object + 0x0Eu, 6u => object + 0x0Eu, 7u
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(024C58) {
    return sor3_hold_begins_24c58(in->a[0]) == sor3_spec_dropped();
}
