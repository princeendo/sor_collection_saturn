/*
 * $001CE8 sor2_draw_panel: the player in A2, the bar's two tiles in D3.
 * Its callers read none of the registers it leaves; work RAM and the port
 * writes are compared. Captures include $001CC4's fall into $001CE8.
 *
 * @every 52
 * @sweep A8 -48 48 --max 32
 * @sweep A8 -16 16 --set8 A8 80 --max 16
 * @sweep 90 0 12 --set8 90 00 --set8 91 00 --max 16
 * @mutant s/if (part <= 0) {/if (part < 0) {/
 * @mutant s/(int)((health >> 1) \& 3u)/(int)(health \& 3u)/
 * @mutant s/TILE_BAR_EMPTY = 0x70u/TILE_BAR_EMPTY = 0x71u/
 * @mutant s/- 0x00060000u/- 0x00040000u/
 * @mutant s/if (n == 0u) return;//
 * @mutant s/(health \& 0x8000u) != 0u ? -1/(health \& 0x8000u) != 0u ? 1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_panel(in->a[2], in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x001CE8u, call, "sor2_draw_panel", 2u)
