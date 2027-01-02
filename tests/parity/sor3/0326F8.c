/*
 * @try FF881D.b=0..3 FF881C.b=0..3 FF8884.l=? FF8894.l=?
 * @try FF881D.b=1 FF881C.b=C..F FF888C.l=0..1 FF889C.l=0..1
 * @try FF881D.b=2 FF881C.b=1C..1F FF888C.l=0..1 FF889C.l=0..1
 * @try FF881D.b=1 FF881C.b=7E..80
 * @try FF881D.b=1 FF881C.b=0 FF8884.l=1FFFF..20001 FF8894.l=1FFFF..20001
 * @try FF881D.b=2 FF881C.b=0..F FF8884.l=100000 FF8894.l=100000
 * @try FF881D.b=2 FF881C.b=10..1D FF8884.l=100000 FF8894.l=100000
 * @try FF881D.b=1 FF881C.b=E FF888C.l=0 FF889C.l=0 FF8884.w=7 FF8894.w=7 FF9200.w=7 FF9202.w=7
 * @mutant ? 0x1F : 0x0F => ? 0x1E : 0x0F
 * @mutant time & 2u => time & 1u
 * @mutant if (!far_moved) => if (far_moved)
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(0326F8) {
    sor3_shake();
    return true;
}
