/*
 * $0104B4 sor2_duel_bar: the player in A2; its callers read no register it leaves. Work
 * RAM and the bar's port writes are compared. The route's captures fill
 * the bars (shown below the health), so sweeps set the shown health
 * above any health ($70), and a negative health (a signed compare).
 *
 * @route duel
 * @every 1
 * @from 2000
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 02 --set8 A8 00 --set8 A9 70 --max 16
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 02 --set8 A8 00 --set8 A9 10 --set8 80 FF --set8 81 F0 --max 16
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 36 --max 16
 * @mutant s/>= STATE_LIMIT/> STATE_LIMIT/
 * @mutant s/shown - 1 : shown + 2/shown - 2 : shown + 2/
 * @mutant s/shown - 1 : shown + 2/shown - 1 : shown + 1/
 * @mutant s/BAR_TILES = 0x87D187DAu/BAR_TILES = 0x87D187D9u/
 * @mutant s/if (life == shown) return;//
 * @mutant s/const int16_t life = (int16_t)/const uint16_t life = (uint16_t)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_duel_bar(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0104B4u, call, "sor2_duel_bar", 2u)
