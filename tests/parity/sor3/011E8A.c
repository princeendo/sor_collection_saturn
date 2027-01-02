/*
 * @try A0+1F.b=0..1F
 * @try A0+1F.b=20..32
 * @try A0+1F.b=80..82 A0+6C.b=55 A0+6D.b=66
 * @try A0+C.w=4E..65 FF88EE.b=0
 * @try A0+C.w=4E..65 FF88EE.b=1
 * @try A0+C.w=57..59 FFF50D.b=0..80/80 FF88EE.b=80
 * @try A0+1E.b=FF A0+58.b=0 A0+5A.b=0 A0+5B.b=FF
 * @mutant kind < 0x58u => kind <= 0x58u
 * @mutant SOR3_ED(k_other_tiles) : => SOR3_ED(k_tiles) :
 * @mutant & 0xFFFEu) => & 0xFFFFu)
 * @mutant | 0x2000u => | 0x4000u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(011E8A) {
    sor3_thing_start_11e8a(in->a[0]);
    return true;
}
