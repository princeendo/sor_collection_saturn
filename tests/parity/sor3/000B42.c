/*
 * @mutant i < 19u => i < 18u
 * @mutant 0x40u => 0x80u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(000B42) {
    sor3_vdp_registers();
    return true;
}
