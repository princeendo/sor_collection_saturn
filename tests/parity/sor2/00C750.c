/*
 * $00C750 sor2_player_hold_hit_state: the player in A2 and the
 * dispatcher's D3.B, from the player dispatcher ($00B47A, $00B516),
 * which reads no register it leaves. The hit test's sound requests that
 * read the Z80 or YM bus (21 captures of 512) replay and are compared
 * since 2026-12-07; nothing follows them here.
 *
 * @route 2p-ms-air
 * @from 3500
 * @every 1
 * @sweep FFFC22 0 0 --or8 1E 01
 * @mutant s/held_state == 6u/held_state == 4u/
 * @mutant s/held_state == 0x0Au/held_state == 0x0Cu/
 * @mutant s/sor2_hit_test(self, d3);//
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u) != 0u) {/OBJ_FLAGS_1E) \& 0x01u) == 2u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_hold_hit_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C750u, call, "sor2_player_hold_hit_state", 2u)
