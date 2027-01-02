/*
 * @mutant port <= 0xA1000Du => port < 0xA1000Du
 * @mutant 0xC0u => 0x40u
 * @mutant 0xA10003u => 0xA10005u
 * @mutant sor3_vdp_registers(); =>
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(JP001DCE) {
    sor3_jp_ports_001dce();
    return true;
}
