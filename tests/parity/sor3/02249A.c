/*
 * @try FFE100.w=0..6 FFE10C.w=1 FFE1DE.b=0 FFE158.b=0
 * @try FFE100.w=13..16 FFE10C.w=1 FFE1DE.b=FE FFE158.b=CF FFE16F.b=FF
 * @try FFE600.w=2 FFE60C.w=13..15 FFE6DE.b=0..1 FFE658.b=10 FFE660.w=E000 FFE058.b=0..FF/FF
 * @try FFE600.w=4 FFE60C.w=1 FFE6DE.b=0 FFE658.b=20 FFE65E.w=E000 FFE058.b=0..FF/FF FFE60E.w=FFFE..FFFF
 * @try FFE300.w=8000 FFE30C.w=1 FFE3DE.b=0 FFE358.b=30..FF/CF FFE360.w=E000 FFE35E.w=E080 FFE058.b=FF FFE0D8.b=FF
 * @try FFE300.w=2 FFE30C.w=1 FFE3DE.b=0 FFE358.b=10 FFE360.w=E300
 * @mutant state >= 6u => state > 6u
 * @mutant state <= 0x14u => state < 0x14u
 * @mutant foe < 0xFFE700u => foe < 0xFFE600u
 * @mutant & 0x3Fu => & 0x7Fu
 * @mutant == 0x14u || => == 0x15u ||
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(02249A) {
    sor3_foes_drop_2249a();
    return true;
}
