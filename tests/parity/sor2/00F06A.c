/*
 * $00F06A sor2_face_target_every8: the enemy in A2, $00F234's bits in
 * D1.W. Its callers load D4 before reading it and read no flag; work RAM
 * is compared.
 *
 * @every 260
 * @sweep FFFC22 0 0 --set8 FFFC11 08 --setreg D1 1
 * @sweep FFFC22 0 0 --set8 FFFC11 10 --setreg D1 6
 * @sweep FFFC22 0 0 --set8 FFFC11 04 --setreg D1 1
 * @mutant s/\& 7u) != 0u) return;/\& 3u) != 0u) return;/
 * @mutant s/| (dirs \& 1u)/| (dirs \& 2u)/
 * @mutant s/\& 0xFFFEu)/\& 0xFFFFu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_face_target_every8(in->a[2], (uint16_t)in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F06Au, call, "sor2_face_target_every8", 2u)
