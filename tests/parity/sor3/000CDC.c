/*
 * Callers read: $000206, $013464 and $01373A, nothing; what stands in D0 and D3 is set again before use.
 * @try FFFF24.w=? FFFF26.l=? x32
 * @try FFFF2A.w=? FFFF2C.l=? x32
 * @mutant 0x0100u => 0x0101u
 * @mutant & 1u) != 0u => & 1u) == 0u
 * @mutant port <= 0xA1000Du => port < 0xA1000Du
 * @mutant port <= 0xA10007u => port < 0xA10007u
 * @mutant port <= 0xA1001Fu => port < 0xA1001Fu
 * @mutant time < 2u => time < 1u
 * @mutant 0xFFFF24u, 0u) ? => 0xFFFF24u, 2u) ?
 * @mutant 0xFFFF2Au, 2u) ? => 0xFFFF2Au, 0u) ?
 * @mutant 0xFFFF2A, 0u => 0xFFFF2B, 0u
 * @mutant 0xA11100u, 0u, 2u => 0xA11100u, 0u, 1u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(000CDC) {
    sor3_pads_find_000cdc();
    return true;
}
