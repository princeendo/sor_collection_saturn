/*
 * Callers read: $01CFA4 reads the carry. If nobody is found, D0.w is what the caller held.
 * @returns C
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 A0+40.w=100 A0+44.w=100 FFDF44.w=100 FFDF40.w=138..148 FFF710.w=80
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 A0+44.w=100 FFDF44.w=100 FFDF40.w=100 A0+40.w=100 FFF710.w=DF..E1
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 A0+44.w=100 FFDF44.w=100 FFDF40.w=200 A0+40.w=200 FFF710.w=DF..E1
 * @try A0+D8.l=FFFFDF00 FFDF00.w=2 A0+44.w=100 FFDF44.w=100 FFDF40.w=7FF0 A0+40.w=7FF0 FFF710.w=7F00
 * @try A0+D8.l=0 D0.w=3F..40 A0+40.w=100 FFF710.w=80
 * @try A0+D8.l=0 D0.w=8000 A0+40.w=100 FFF710.w=80
 * @mutant < 0x40u => <= 0x40u
 * @mutant camera + 0x20u) <= x => camera + 0x20u) < x
 * @mutant camera + 0x120u) >= x => camera + 0x120u) > x
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01DD24) {
    sor3_seen_t seen = {in->a[2], (uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]};
    return sor3_near_1dd24(in->a[0], &seen) == sor3_flag(ref, 'C');
}
