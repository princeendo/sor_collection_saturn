/*
 * $00B44E sor2_player_tick_free: the player in A2, the other in A1,
 * buttons in D7.W, the caller's D3.B. Its callers read no register or flag
 * it leaves; work RAM is compared.
 *
 * The sweeps move the player by more x and y speed, and press buttons
 * with and without FCC9 (the buttons ignored), and redraw the score
 * (+$99 set). The join route's captures start after its last call.
 *
 * @every 2
 * @sweep 40 -2 2
 * @sweep 44 -2 2
 * @sweep FFFC22 0 0 --setreg D7 0C0C
 * @sweep FFFC22 0 0 --setreg D7 0C0C --set8 FFFCC9 01
 * @sweep FFFC22 0 0 --set8 99 FF
 * @mutant s/!= 0u) buttons = 0u;/== 0xFFu) buttons = 0u;/
 * @mutant s/OBJ_TIMER, 0x78u)/OBJ_TIMER, 0x77u)/
 * @mutant s/table + state - 2u/table + state - 4u/
 * @mutant s/    sor2_draw_score(self);/    (void)0;/
 * @mutant s/sor2_w32(self + 0x02u, x + /sor2_w32(self + 0x02u, 0u + /
 * @mutant s/sor2_w32(self + 0x40u, 0u);/(void)0;/
 * @mutant s/sor2_r32(self + 0x24u) + sor2_r32(self + 0x44u)/sor2_r32(self + 0x24u) - sor2_r32(self + 0x44u)/
 * @mutant s/y + sor2_r32(self + 0x5Eu)/y + sor2_r32(self + 0x5Au)/
 * @mutant s/sor2_w32(self + 0x44u, 0u);/(void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_tick_free(in->a[2], in->a[1], (uint16_t)in->d[7], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B44Eu, call, "sor2_player_tick_free", 2u)
