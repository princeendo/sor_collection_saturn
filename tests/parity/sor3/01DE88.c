/*
 * Callers read: $01D7C2 stores D0.w at +$70, and $01DF1A, which it calls next, reads D0.w.
 * @returns D0.w
 * @unreached 01DEB8>01DF00 the distance aside is over $10 here, for $01DE9E took the others
 * @unreached 01DECC>01DEE8 the distance aside is over $10 here, for $01DE9E took the others
 * @unreached 01DEE8 the distance aside is over $10 here, for $01DE9E took the others
 * @unreached 01DEEA the distance aside is over $10 here, for $01DE9E took the others
 * @unreached 01DF00 the distance aside is over $10 here, for $01DE9E took the others
 * @unreached 01DF02 the distance aside is over $10 here, for $01DE9E took the others
 * @try A0+74.w=E200 FFE200.w=2 A0+40.w=100 A0+44.w=100 FFE240.w=EF..F1 FFE244.w=F0 A0+70.w=9
 * @try A0+74.w=E200 FFE200.w=2 A0+40.w=100 A0+44.w=100 FFE240.w=10F..111 FFE244.w=107..109 A0+70.w=9
 * @try A0+74.w=E200 FFE200.w=2 A0+40.w=100 A0+44.w=100 FFE240.w=C0..140/80 FFE244.w=F7..F9 A0+70.w=9
 * @try A0+74.w=E200 FFE200.w=2 A0+40.w=100 A0+44.w=100 FFE240.w=C0..140/80 FFE244.w=C0..140/80 A0+70.w=9
 * @try A0+74.w=E200 FFE200.w=0 A0+70.w=9
 * @mutant seen->x <= 0x10u => seen->x < 0x10u
 * @mutant seen->y <= 8u => seen->y < 8u
 * @mutant right ? 2u : 6u => right ? 6u : 2u
 * @mutant right ? 3u : 5u => right ? 5u : 3u
 * @mutant right ? 1u : 7u => right ? 7u : 1u
 * @mutant seen)) return 4u; => seen)) return 5u;
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01DE88) {
    sor3_seen_t seen = {in->a[2], (uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]};
    return sor3_way_1de88(in->a[0], &seen) == (uint16_t)ref->end.d[0];
}
