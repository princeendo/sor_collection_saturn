/*
 * @unreached 0014DC>00152A $001464 writes to work RAM with it
 * @unreached 0014DC>001534 $001464 writes to work RAM with it
 * @mutant n = size - at < PIECE ? size - at : PIECE => n = 32u
 * @mutant sor3_stream(src, at, n) => sor3_stream(src, 0u, n)
 * @mutant code_table(src); =>
 * @mutant (9u - bits) => (8u - bits)
 * @mutant pixel = row & 0xFu => pixel = row & 0x7u
 * @mutant n = 1u << (8u - bits) => n = 1u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(001452) {
    sor3_nemesis_vdp(in->a[0]);
    return true;
}
