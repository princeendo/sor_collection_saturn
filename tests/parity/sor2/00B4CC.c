/*
 * $00B4CC sor2_player_tick: the player in A2, the other in A1, buttons in
 * D7.W, the caller's D3.B. The stage frame's area flow reads the D6.W and
 * D7.W it leaves (the move's), compared here with the A6 it passes on;
 * its callers read no other register or flag it leaves; work RAM is
 * compared.
 *
 * The route and join captures run the lifted state handlers. The sweeps
 * press start with no lives left (+$82 -1) and with the buttons ignored
 * (FCC9), press button bit 6 instead, count the timer +$50 down from 0-2,
 * and redraw the score (+$99 set). Two force a state: a jump (state
 * $18) steered by D7 bits 2-3, and waiting to join (state $36) with
 * start. D3.B reaches the hit test only through the captures' own
 * attacks: a forced attack or kind reads data the packs lack (capture
 * 19: $0051D8), so no mutant checks it.
 *
 * Unreplayable: 13 of the 621 captures request sound through the driver
 * reading the Z80 bus, which no replay answers (with --device-reads the
 * driver's synthetic answers then differ); the rest pass. The pause
 * itself (start with lives left: FC3F set, sound 0) has no check: every
 * replay of it stops in the driver the same way.
 *
 * @every 48
 * @unreplayable
 * @sweep FFFC22 0 0 --setreg D7 40
 * @sweep FFFC22 0 0 --setreg D7 80 --set8 82 FF
 * @sweep FFFC22 0 0 --setreg D7 80 --set8 FFFCC9 01
 * @sweep 50 0 2 --set8 50 00 --set8 51 00
 * @sweep FFFC22 0 0 --set8 99 FF
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 18 --set8 48 00 --set8 3A 00 --set8 3B 05 --set8 4B 00 --setreg D7 0C0C
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 36 --set8 82 FF --setreg D7 80
 * @mutant s/!= 0u) buttons = 0u;/== 0xFFu) buttons = 0u;/
 * @mutant s/(buttons \& 0x80u) != 0u/(buttons \& 0x40u) != 0u/
 * @mutant s/OBJ_LIVES) \& 0x8000u) == 0u/OBJ_LIVES) \& 0x8000u) != 0u/
 * @mutant s/(uint16_t)(timer - 1u)/(uint16_t)(timer - 2u)/
 * @mutant s/if (state == 0u) return;/if (state == 2u) return;/
 * @mutant s/table + state - 2u/table + state - 4u/
 * @mutant s/sor2_player_walk(self, buttons)/sor2_player_walk(self, 0u)/
 * @mutant s/sor2_jump_state(self, d3, buttons)/sor2_jump_state(self, d3, 0u)/
 * @mutant s/case 0x00C9B4u: sor2_leap_kind2(self)/case 0x00C9B4u: sor2_leap_kind4(self)/
 * @mutant s/sor2_player_wait_start(self, other, buttons)/sor2_player_wait_start(self, self, buttons)/
 * @mutant s/case 0x00BC80u: sor2_player_timer_out(self)/case 0x00BC80u: sor2_wait_to_enter(self)/
 * @mutant s/    sor2_draw_score(self);/    (void)0;/
 * @mutant s/    return sor2_player_move_bounded(self, in);/    return in;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_player_tick(in->a[2], in->a[1], (uint16_t)in->d[7], sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_D6 | SOR2_LEFT_D7 | SOR2_LEFT_A6);
}

SOR2_PARITY_ENTRY(0x00B4CCu, call, "sor2_player_tick", 2u)
