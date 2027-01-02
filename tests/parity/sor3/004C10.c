/*
 * @try FFF72A.w=0..1 FFF662.w=0..2
 * @try FFF72A.w=100 FFF662.w=0
 * @try FFF72A.w=0 FFF662.w=8000..8001
 * @try FFF72A.w=0 FFF662.w=0 A0+E.w=0..12
 * @mutant != 0u) { => == 0u) {
 * @mutant 990u => 991u
 * @mutant - 1u) => - 2u)
 * @mutant left & 0x8000u => left & 0x4000u
 * @mutant << 3 => << 2
 * @mutant object, 0x0Cu => object, 0x0Eu
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(004C10) {
    sor3_letter_004c10(in->a[0]);
    return true;
}
