/*
 * @alike 007310 in Japan's cartridge there is code at the USA's address, no stream that ends
 * @alike 007326 in Japan's cartridge there is code at the USA's address, no stream that ends
 * @mutant 0x6200u => 0x6201u
 * @mutant 0x6700u => 0x6701u
 * @mutant SOR3_ED(k_tiles_007326) => SOR3_ED(k_tiles_007306)
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(007306) {
    sor3_battle_tiles_007306();
    return true;
}
