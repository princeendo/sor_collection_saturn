/*
 * Callers read: $0159AC, whose end it is: nothing. If nobody is there +$D8 is 0 behind the search, and the
 * original then reads the cartridge at $40 and $0E as the other's place and frame: no guard, so the C
 * stops there in this run.
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 FFF710.w=100 A0+40.w=CF..D1 FFDF40.w=100
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 FFF710.w=100 A0+40.w=25F..261 FFDF40.w=300
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 FFF710.w=0 A0+40.w=FFCF..FFD1 FFDF40.w=10
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 FFF710.w=7F00 A0+40.w=7F10 FFDF40.w=7F20
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 FFF710.w=100 A0+40.w=100 FFDF40.w=19F..1A1 A0+44.w=100 FFDF44.w=F0..110/20 A0+E.w=0..1
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 FFF710.w=100 A0+40.w=180 FFDF40.w=17F..181 A0+44.w=100 FFDF44.w=100 FFDF0E.w=35..38
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 FFF710.w=100 A0+40.w=180 FFDF40.w=230 A0+50.l=12345 A0+54.l=FFFF1234 A0+44.l=801234
 * @try A0+D8.l=FFFFDF00 FFDF00.w=60 FFF710.w=100 A0+40.w=0 A0+1E.b=0 A0+E.w=FFFF D1.w=3 D2.w=9
 * @mutant seen->x < 0xA0u => seen->x <= 0xA0u
 * @mutant 0xFF60u : 0xA0u => 0xA0u : 0xFF60u
 * @mutant == 0x36u => == 0x34u
 * @mutant == to >> 15 => != to >> 15
 * @mutant 0xFFD0u, 0x160u => 0xFFD1u, 0x160u
 * @mutant object + 0x1Eu, 0x82u => object + 0x1Eu, 0x80u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(015B4A) {
    sor3_seen_t seen = {in->a[2], (uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]};
    sor3_foe_15b4a(in->a[0], &seen);
    return true;
}
