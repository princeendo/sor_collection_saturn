/*
 * @try FFFB02.l=1..3 FF8815.b=0..3 FF8814.b=0..1
 * @try FFFB02.l=2 FF8815.b=1 FFDF00.w=2 FFDF0C.w=15..17 FFDF3C.w=7FFF..8000 FFDF5B.b=0..20/20 FFDF58.b=0
 * @try FFFB02.l=2 FF8815.b=1 FFE600.w=2 FFE60C.w=0 FFE63C.w=8000 FFE65B.b=DF FFE658.b=0..30/10
 * @mutant != 2u => < 2u
 * @mutant & 0x30u => & 0x10u
 * @mutant == 0x16u => == 0x18u
 * @mutant < 0xFFE700 => < 0xFFE600
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(002698) {
    sor3_push_players();
    return true;
}
