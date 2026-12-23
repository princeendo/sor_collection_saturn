/*
 * $01040A sor1_fill12: D1 to A1; $00416E goes on from A1.
 *
 * @sweep FFFF00 0 0 --setreg A1 FFFFB900 --setreg D1 12345678 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB90A 00 --set8 FFB90B 00
 * @mutant s/i < 12u; i += 4u/i < 8u; i += 4u/
 * @mutant s/dst + 12u/dst + 8u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_fill12(in->a[1], in->d[1]) == ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x01040Au, call, "sor1_fill12", 0u)
