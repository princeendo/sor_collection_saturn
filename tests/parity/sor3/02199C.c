/*
 * @try FFF66E.w=0
 * @try FFF724.l=? x4
 * @mutant 0x20u) == 0u => 0x20u) != 0u
 * @mutant & 2u) != 0u => & 2u) == 0u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02199C) {
    sor3_cells_send_2199c();
    return true;
}
