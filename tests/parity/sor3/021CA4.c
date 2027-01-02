/*
 * @returns D0.w
 * @try FFF515.b=0..1 D3.w=2..3 D2.w=5..25 D1.w=0..3
 * @try FFF515.b=1 D3.w=20 D2.w=F..25 D1.w=0..3
 * @try FFF515.b=0 D3.w=B..15 D2.w=10..11 D1.w=0..1
 * @try FFF515.b=80 D3.w=20 D2.w=4F..51 D1.w=0..3
 * @try FFF515.b=1 D3.w=3 D2.w=800F..8010 D1.w=3
 * @try FFF515.b=1 D3.w=8000 D2.w=0..1 D1.w=3
 * @try FFF515.b=0 D3.w=8000 D2.w=8000 D1.w=FFFF
 * @try FFF515.b=0..1 D3.w=1..2 D2.w=100 D1.w=FFFC..FFFF
 * @mutant seen->y <= 2u => seen->y < 2u
 * @mutant x <= 0x0Cu => x < 0x0Cu
 * @mutant x <= 0x14u => x < 0x14u
 * @mutant x <= 0x40u => x < 0x40u
 * @mutant seen->x <= 0x10u => seen->x < 0x10u
 * @mutant seen->y <= 0x0Cu => seen->y < 0x0Cu
 * @mutant seen->y <= 0x14u => seen->y < 0x14u
 * @mutant & 15u; => & 31u;
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021CA4) {
    const sor3_seen_t seen = {0u, 0u, (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]};
    return sor3_way_round_21ca4(&seen) == (uint16_t)ref->end.d[0];
}
