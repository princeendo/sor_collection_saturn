/*
 * $022F10 sor2_story_draw_map: the map at A6, the write command D5, the
 * columns D7.W, the rows D6.W and the tile offset D4.W. Its callers
 * restore SR and return, reading no register. The port writes are
 * compared.
 *
 * @every 1
 * @mutant s/VDP_ROW = 0x00800000u/VDP_ROW = 0x00400000u/
 * @mutant s/} while (n-- != 0u);/} while (--n != 0u);/
 * @mutant s/} while (rows-- != 0u);/} while (--rows != 0u);/
 * @mutant s/src, 2u)) + tile_add)/src, 2u)))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_draw_map(in->a[6], in->d[5], (uint16_t)in->d[7], (uint16_t)in->d[6], (uint16_t)in->d[4]);
    return true;
}

SOR2_PARITY_ENTRY(0x022F10u, call, "sor2_story_draw_map", 6u)
