/*
 * Callers read: $0029BE, nothing; it gives both calls the list in A1.
 * Z at the entry is for $FFFF32 or $FFFF33, which the caller has just looked at: clear with a pad of six buttons.
 * No capture has one, so these tries come from a row that starts with Z clear.
 * @try A1.l=2AF6 A0+0.w=57..58 A0+44.w=A7..A8 A0+40.w=2C8 D5.w=FFFF D6.b=1
 * @try A1.l=2AF6 A0+0.w=2 A0+44.w=90 A0+40.w=2B7..2B8 D5.w=FFFF D6.b=1
 * @try A1.l=2AF6 A0+0.w=2 A0+44.w=90 A0+40.w=2D7..2D8 D5.w=FFFF D6.b=1
 * @try A1.l=2AF6 A0+0.w=2 A0+44.w=90 A0+40.w=5D0 D5.w=FFFF D6.b=0..1
 * @try A1.l=2AF6 A0+0.w=2 A0+44.w=90 A0+40.w=210 D5.w=2 D6.b=0..1 A0+F.b=0..1
 * @try A1.l=2AF6 A0+0.w=2 A0+44.w=90 A0+40.w=210 D5.w=200 D6.b=FE..FF A0+F.b=0..1
 * @try A1.l=2AF6 A0+0.w=8000 A0+44.w=90 A0+40.w=210 D5.w=FFFF D6.b=1
 * @try A1.l=2AF6 A0+0.w=2 A0+44.w=8000 A0+40.w=210 D5.w=FFFF D6.b=1
 * @try A1.l=2AF6 A0+0.w=2 A0+44.w=90 A0+40.w=FFF8 D5.w=FFFF D6.b=1
 * @try A1.l=3A3C A0+0.w=57..58 A0+44.w=A7..A8 A0+40.w=2C8 D5.w=FFFF D6.b=1
 * @try A1.l=3A3C A0+0.w=2 A0+44.w=90 A0+40.w=2B7..2B8 D5.w=FFFF D6.b=1
 * @try A1.l=3A3C A0+0.w=2 A0+44.w=90 A0+40.w=2D7..2D8 D5.w=FFFF D6.b=1
 * @try A1.l=3A3C A0+0.w=2 A0+44.w=90 A0+40.w=5D0 D5.w=FFFF D6.b=0..1
 * @try A1.l=3A3C A0+0.w=2 A0+44.w=90 A0+40.w=210 D5.w=2 D6.b=0..1 A0+F.b=0..1
 * @try A1.l=3A3C A0+0.w=2 A0+44.w=90 A0+40.w=210 D5.w=200 D6.b=FE..FF A0+F.b=0..1
 * @try A1.l=3A3C A0+0.w=8000 A0+44.w=90 A0+40.w=210 D5.w=FFFF D6.b=1
 * @try A1.l=3A3C A0+0.w=2 A0+44.w=8000 A0+40.w=210 D5.w=FFFF D6.b=1
 * @try A1.l=3A3C A0+0.w=2 A0+44.w=90 A0+40.w=FFF8 D5.w=FFFF D6.b=1
 * @try A1.l=2AE6 D5.w=FFFF D6.b=1
 * @try A1.l=3A2C D5.w=FFFF D6.b=1
 * @try from 00326E A0.l=FFFFDF00 A1.l=2AF6 FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=0..2/2 D6.b=0..1 FFDF0F.b=0..1
 * @try from 00326E A0.l=FFFFDF00 A1.l=2AF6 FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=0..200/200 D6.b=0..1 FFDF0F.b=0..1
 * @try from 00326E A0.l=FFFFDF00 A1.l=2AF6 FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=FDFF D6.b=1 FFDF0F.b=0..1
 * @try from 00326E A0.l=FFFFDF00 A1.l=2AF6 FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=FFFD D6.b=1 FFDF0F.b=0..1
 * @try from 00326E A0.l=FFFFDF00 A1.l=3A3C FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=0..2/2 D6.b=0..1 FFDF0F.b=0..1
 * @try from 00326E A0.l=FFFFDF00 A1.l=3A3C FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=0..200/200 D6.b=0..1 FFDF0F.b=0..1
 * @try from 00326E A0.l=FFFFDF00 A1.l=3A3C FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=FDFF D6.b=1 FFDF0F.b=0..1
 * @try from 00326E A0.l=FFFFDF00 A1.l=3A3C FFDF00.w=2 FFDF44.w=90 FFDF40.w=210 D5.w=FFFD D6.b=1 FFDF0F.b=0..1
 * @mutant pad & 1u) != 0u => pad & 1u) == 0u
 * @mutant & 1u) != 0u ? 0x0002u : 0x0200u => & 1u) == 0u ? 0x0002u : 0x0200u
 * @mutant if (!up) return; =>
 * @mutant >= 0x58u => > 0x58u
 * @mutant >= 0xA8u => > 0xA8u
 * @mutant x - 0x10u => x - 0x11u
 * @mutant x + 0x10u => x + 0x0Fu
 * @mutant left >= at => left > at
 * @mutant right < at => right <= at
 * @mutant i <= last => i < last
 * @mutant way[3] => way[2]
 * @mutant sor3_sound_request(1u) => sor3_sound_request(2u)
 * @mutant 0xFFF508, 1u => 0xFFF508, 2u
 * @mutant 0xFFF512, 0xFFu => 0xFFF512, 1u
 * @mutant 0xFFF50F, 1u => 0xFFF50F, 2u
 * @mutant 0xFFC0u => 0xFFC1u
 * @mutant 0xFF88CC, 0u => 0xFF88CC, 1u
 * @mutant 0xFF88D0, 0u => 0xFF88D0, 1u
 * @mutant sor3_palette_keep(); =>
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(002A82) {
    const bool six = sor3_edition != SOR3_JP && (in->sr & 4u) == 0u;
    sor3_way_out_002a82(in->a[0], in->a[1], six, (uint16_t)in->d[5], (uint8_t)in->d[6]);
    return true;
}
