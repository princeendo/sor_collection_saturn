/*
 * No route ran it.
 * No result. Its one caller is the table of $02B7B8, which then jumps to $001C44; that writes D0,
 * A1 and D1 before it reads them, and this row changes D0 only.
 * @try from 02D0BE A0+3C.l=FFFF0000 A0+4C.l=FFFF..10001 A0+48.l=12345678
 * @try from 02D0BE A0+3C.l=0 A0+4C.l=FFFFFFFF A0+48.l=FFFF0000 A0+54.l=5 A0+E.w=FFFE..FFFF
 * @try from 02D0BE A0+3C.l=0 A0+4C.l=0 A0+48.l=FFFF0000 A0+54.l=5 A0+E.w=FFFE..FFFF
 * @try from 02D0BE A0+3C.l=7FFFFFFF A0+4C.l=0..1 A0+54.l=FFFFFFFF
 * @mutant 16u << 10 => 16u << 11
 * @mutant 0x80000000u) != 0u => 0x80000000u) == 0u
 * @mutant 1u) | 2u => 1u) | 4u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02D07E) {
    sor3_foe_falls_2d07e(in->a[0]);
    return true;
}
