/*
 * @try FFF72A.w=0..1 FFF662.w=0..2
 * @try FFF72A.w=100 FFF662.w=0
 * @try FFF72A.w=0 FFF662.w=8000..8001
 * @try FFF72A.w=0 FFF662.w=0 A0+E.w=0..12
 * @try FFF72A.w=0 FFF662.w=0 A0+E.w=14..28
 * @mutant letter >= 0x16u => letter > 0x16u
 * @mutant letter - 10u => letter - 11u
 * @mutant != 0u) { => == 0u) {
 * @mutant 660u => 661u
 * @mutant - 1u) => - 2u)
 * @mutant left & 0x8000u => left & 0x4000u
 * @mutant << 3 => << 2
 * @mutant object, 0x0Cu => object, 0x0Eu
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(004C4E) {
    sor3_letter_004c4e(in->a[0]);
    return true;
}
