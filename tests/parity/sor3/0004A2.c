/*
 * @try FFFF24.b=3 FFF704.w=? FFFF26.w=? FFFF28.w=? FFFB13.b=0..1 x4
 * @try FFFF2A.b=3 FFF708.w=? FFFF2C.w=? FFFF2E.w=? FFFB13.b=0..1 x4
 * @mutant 0xFFF704u, 0xFFFF24u => 0xFFF704u, 0xFFFF2Au
 * @mutant 0xFFF708u, 0xFFFF2Au => 0xFFF706u, 0xFFFF2Au
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(0004A2) {
    sor3_pads6_0004a2();
    return true;
}
