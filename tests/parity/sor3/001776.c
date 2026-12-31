/*
 * @dead FFF490 FFF493 the running stream: its address here, there the place in the packed bytes
 * @dead FFF4D0 FFF4E7 what the original keeps of the packed bytes
 * @dead FFF800 FFF9FF the code table, which only the unpackers read
 * @try FFF4E8.w=0..1
 * @try FFF490.l=0 FFF4E8.w=0
 * @mutant / TILE)); => / TILE + 1u));
 * @mutant || sor3_r16(TILES_LEFT) != 0u => 
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(001776) {
    sor3_queue_start();
    return true;
}
