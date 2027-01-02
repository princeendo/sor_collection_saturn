/*
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=0..18 D1.w=1A A0+64.w=1080 A0+66.w=1080 A0+40.w=10A0 A0+44.w=10A0
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=C D1.w=1A A0+40.w=FDF..FE1 A0+44.w=1080
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=C D1.w=1A A0+40.w=113F..1141 A0+44.w=1080
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=C D1.w=1A A0+40.w=1080 A0+44.w=FEB..FED
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=C D1.w=1A A0+40.w=1080 A0+44.w=10FB..10FD
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=0 D1.w=1A A0+64.w=1080 A0+66.w=FDF..FE1
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=0 D1.w=1A A0+64.w=FE7..FE9 A0+66.w=1080
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=4 D1.w=7..9 A0+64.w=1080 A0+66.w=1080 A0+A.b=0..80/80
 * @try A0+58.b=8 FFF606.w=3 FFF710.w=1000 FFF718.w=1000 A0+62.b=7..9 D1.w=8 A0+64.w=1080 A0+66.w=1080
 * @try A0+58.b=8 FFF606.w=4F..51 A0+62.b=4 D1.w=8 A0+63.b=5
 * @try A0+58.b=0..8/8 A0+63.b=0..1 D1.w=1A
 * @try A0+58.b=FF A0+63.b=80..82 D1.w=1A
 * @mutant entry >= below => entry > below
 * @mutant step < 0x16u => step < 0x14u
 * @mutant step >= 0x0Cu => step > 0x0Cu
 * @mutant - (size & 0xFFu) =>
 * @mutant & 0xF7u => & 0xF6u
 * @mutant != 0x50u => < 0x50u
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(0020E4) {
    sor3_mark(in->a[0], (uint16_t)in->d[1]);
    return true;
}
