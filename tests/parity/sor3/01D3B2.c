/*
 * Callers read: $01CCD8, the kind's handler, nothing.
 * @alike 01D420 the USA's address is no stream in Japan's cartridge, and the unpacker finds no end there
 * @alike 01D432 the same; the C's own addresses are checked, for the packs have a stream at no other
 * @try A0+1E.b=0..1 A0+E.w=39..3C A0+D0.w=0..3 A0+DE.b=0
 * @try A0+1E.b=FE A0+E.w=39 A0+D0.w=8000 A0+5A.b=FF A0+44.w=FFF0
 * @mutant == 0x3Au => == 0x38u
 * @mutant what == 1u => what == 2u
 * @mutant 0x44u, 0x40u => 0x44u, 0x41u
 * @mutant 0xFF6D00u => 0xFF6D20u
 * @mutant 0xDEu, 0x80u => 0xDEu, 0x40u
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01D3B2) {
    sor3_foe_1d3b2(in->a[0]);
    return true;
}
