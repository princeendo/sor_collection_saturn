/*
 * Callers read: $013F86, the boss's handler, nothing.
 * @try A0+D4.w=0..1 A0+D0.w=0..1 A0+C6.b=7F..80 A0+1E.b=FF
 * @try A0+D4.w=0 A0+D0.w=8000..8001 A0+48.l=? A0+4C.l=? A0+C8.l=? x3
 * @try A0+D4.w=8000..8001 A0+D0.w=5
 * @mutant 0x353u => 0x354u
 * @mutant object + 0x48u, speed => object + 0x4Cu, speed
 * @mutant (object + 0xC6u) & 0x80u => (object + 0xC6u) & 0x40u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(0154B4) {
    sor3_foe_154b4(in->a[0]);
    return true;
}
