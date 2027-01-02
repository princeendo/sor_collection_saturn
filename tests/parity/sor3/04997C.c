/*
 * @returns C
 * @try FFF5A0.b=0..1 FFF5A1.b=0..1
 * @try FFF5A2.l=? FFF5A6.l=? FFF5AA.l=? FFF5AE.l=? FFF5B2.l=? FFF5B6.l=? FFF5BA.l=? x4
 * @try FFF5A0.l=1010101 FFF5A4.l=1010101 FFF5A8.l=1010101 FFF5AC.l=1010101 FFF5B0.l=1010101 FFF5B4.l=1010101 FFF5B8.l=1010101 FFF5BC.l=1010101
 * @mutant entry + 8u => entry + 6u
 * @mutant != 0u => == 0u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04997C) {
    return sor3_list_done_04997C(in->a[1]) == sor3_flag(ref, 'C');
}
