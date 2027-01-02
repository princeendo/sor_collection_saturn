/*
 * @try FFF616.w=FFFF FFF618.w=FFFF
 * @mutant 0xFFF616 : 0xFFF618 => 0xFFF618 : 0xFFF616
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00DE6C) {
    (void)ref;
    sor3_player_de6c(in->a[0]);
    return true;
}
