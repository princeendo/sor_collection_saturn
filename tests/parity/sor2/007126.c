/*
 * $007126 sor2_select_draw: no register inputs; its callers read no
 * register it leaves. Work RAM, the port writes and the version reads are
 * compared, in order. Sweeps take a game for one ($FC18 = 0) and every
 * character for each player.
 *
 * @from 1405
 * @every 1
 * @device-reads
 * @sweep FFFC18 -1 -1
 * @sweep FFEF0C 0 6 --step 2 --set8 FFEF0D 00
 * @sweep FFF00C 0 6 --step 2 --set8 FFF00D 00
 * @sweep FFFC11 0 0 --set8 FFFC11 00
 * @mutant s/off == 0x0018u) names += 8u/off == 0x0010u) names += 8u/
 * @mutant s/off == 0x000Cu) map += 0x14u/off == 0x000Cu) map += 0x10u/
 * @mutant s/if (!export_console() \&\& off == 0x000Cu)/if (export_console() \&\& off == 0x000Cu)/
 * @mutant s/((uint16_t)(sor2_r16(rec + REC_KIND) << 5) + x0)/((uint16_t)(sor2_r16(rec + REC_KIND) << 4) + x0)/
 * @mutant s/put_cursor(0xFFFFFA20u, P2, 0x009Au, 0x0046u)/put_cursor(0xFFFFFA20u, P2, 0x009Au, 0x0026u)/
 * @mutant s/| 0x10u));/| 0x20u));/
 * @mutant s/if (sor2_r16(GAME_MODE) != 0u) sor2_select_mark(P2);/sor2_select_mark(P2);/
 * @mutant s/? PORTRAIT_TAKEN_ATTR : PORTRAIT_ATTR/? PORTRAIT_ATTR : PORTRAIT_ATTR/
 * @mutant s/    sor2_w32(CHOSE, 0u);//
 * @mutant s/0x68B40003u);/0x68980003u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_select_draw();
    return true;
}

SOR2_PARITY_ENTRY(0x007126u, call, "sor2_select_draw", 0u)
