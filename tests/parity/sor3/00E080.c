/*
 * @try FFFB02.l=5 FF881A.b=4 A0+5C.w=0 A0+58.b=80 A0+FA.b=0..3 A0+FB.b=0..2 A0+0.w=2 A0+6C.b=0..2
 * @try FFFB02.l=5 FF881A.b=4 A0+5C.w=0 A0+58.b=80 A0+FA.b=1 A0+FB.b=1 A0+0.w=57..59 A0+6C.b=7F..81
 * @try FFFB02.l=5 FF881A.b=4 A0+5C.w=0 A0+58.b=80 A0+FA.b=0 A0+FB.b=0..1 A0+0.w=8000
 * @try FFFB02.l=4..6 FF881A.b=3..5 A0+5C.w=0 A0+58.b=80
 * @try FFFB02.l=20005 FF881A.b=4 A0+5C.w=0 A0+58.b=80
 * @try FFFB02.l=5 FF881A.b=4 A0+5C.w=0..1 A0+58.b=0..80/80
 * @mutant 0x58u) return; => 0x5Au) return;
 * @mutant life <= 1 => life <= 0
 * @mutant 23u => 24u
 * @mutant != 4u || => != 5u ||
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00E080) {
    (void)ref;
    sor3_player_e080(in->a[0]);
    return true;
}
