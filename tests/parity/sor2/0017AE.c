/*
 * $0017AE sor2_draw_byte_map: the bytes at A6, the write command D5,
 * the DBF counts D7.W (tiles) and D6.W (rows), the tiles' high byte in
 * D4.W. Its callers set those again before the next call; A6 is
 * compared as $0017D0's is. Work RAM and the port writes are compared.
 * It runs on the character select screen, before Stage 1.
 *
 * @from 1400
 * @every 1
 * @mutant s/attr \& 0xFF00u/attr \& 0xFE00u/
 * @mutant s/ROW_STEP = 0x00800000u/ROW_STEP = 0x00400000u/
 * @mutant s/} while (c-- != 0u);/} while (--c != 0u);/
 * @mutant s/} while (rows-- != 0u);/} while (--rows != 0u);/
 * @mutant s/    return src;/    return src + 1u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t end = sor2_draw_byte_map(in->a[6], in->d[5], (uint16_t)in->d[7], (uint16_t)in->d[6],
                                            (uint16_t)in->d[4]);
    return end == ref->end.a[6];
}

SOR2_PARITY_ENTRY(0x0017AEu, call, "sor2_draw_byte_map", 0u)
