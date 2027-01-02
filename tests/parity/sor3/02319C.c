/*
 * @try FFFB04.w=4..6 FFFB02.w=0 FF881A.b=3..5 FFE100.w=1 FFE16C.b=1 FFE18A.b=0
 * @try FFFB04.w=5 FFFB02.w=0..1 FF881A.b=4 FFE100.w=0..1 FFE16C.b=0..2 FFE18A.b=0..1
 * @try FFFB04.w=5 FFFB02.w=0 FF881A.b=4 FFE600.w=8000 FFE66C.b=1 FFE68A.b=0..80/80 FFE658.b=0..FF/FF FFE60E.w=FFFE..FFFF FFE64C.l=? FFE65E.l=? FFE636.w=5
 * @try FFFB04.w=5 FFFB02.w=8000 FF881A.b=4 FFE600.w=1 FFE66C.b=1
 * @mutant != 4u => != 3u
 * @mutant left != 0u => left > 1u
 * @mutant & 0x2Fu => & 0x3Fu
 * @mutant foe < 0xFFE700u => foe < 0xFFE600u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(02319C) {
    sor3_poison_2319c();
    return true;
}
