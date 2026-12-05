/*
 * $0017D0 sor2_draw_tile_map: the words at A6, the write command D5,
 * the DBF counts D7.W (tiles) and D6.W (rows). Its callers may read A6
 * after it (compared); no other register. Work RAM and the port writes are
 * compared.
 *
 * @every 1
 * @mutant s/ROW_STEP = 0x00800000u/ROW_STEP = 0x00400000u/
 * @mutant s/} while (c-- != 0u);/} while (--c != 0u);/
 * @mutant s/} while (rows-- != 0u);/} while (--rows != 0u);/
 * @mutant s/src += 2u;/src += 4u;/
 * @mutant s/    return src;/    return src + 1u;/
 * @mutant s/const uint32_t n = (uint32_t)cols + 1u;/const uint32_t n = (uint32_t)cols;/
 * @mutant s/src += 2u \* n;/src += 2u * n + 2u;/
 *
 * The mutants of the word loop (c--, src += 2u) reach only rows read from
 * outside work RAM; the last two, the work RAM rows' one call
 * (sor2_vdp_data_words).
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t end = sor2_draw_tile_map(in->a[6], in->d[5], (uint16_t)in->d[7], (uint16_t)in->d[6]);
    return end == ref->end.a[6];
}

SOR2_PARITY_ENTRY(0x0017D0u, call, "sor2_draw_tile_map", 0u)
