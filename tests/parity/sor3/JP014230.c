/*
 * With no column (open 0..7; the game never has it) the C stops. No @faults: the loop that
 * overwrites work RAM is no place where the code ends, and the original never comes back from it.
 * @returns C
 * @try FFF686.w=0..E/2 FFF682.w=0..10/10
 * @try FFF686.w=0 FFF682.w=76..79 FFF69C.b=0..1
 * @try FFF686.w=2 FFF682.w=7FF8..8000/8 FFF69C.b=0..80/80
 * @try FFF686.w=2 FFF682.w=80 FFF69C.b=0 FFF69E.l=2ABFFF..2AC001 FFF6A2.w=FFD0 FFF6A4.w=30
 * @try FFF686.w=2 FFF682.w=80 FFF69C.b=0 FFF69E.l=2AC000 FFF6A2.w=FFCF..FFD1 FFF6A4.w=2F..31
 * @try FFF686.w=2 FFF682.w=80 FFF69C.b=0 FFF69E.l=500000 FFF6A2.w=FFD0 FFF6A4.w=30
 * @mutant open < 0x80u => open <= 0x80u
 * @mutant 0xFF003Cu => 0xFF003Eu
 * @mutant 0xFF5000u => 0xFF4000u
 * @mutant ? left : 0u => ? 0u : left
 * @mutant 2u * columns << 16 => columns << 16
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP014230) {
    return sor3_jp_open_14230() == sor3_flag(ref, 'C');
}
