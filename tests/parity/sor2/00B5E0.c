/*
 * $00B5E0 sor2_player_select: the player in A2, the other player in A1,
 * the buttons in D7.W. $00B4CC's caller reads the A6 it leaves (the
 * face pointer), compared here with the caller's A6 passed in; its
 * callers read no other register; work RAM, the VDP port writes and the
 * version read are compared.
 *
 * The route never calls it; the join script gives nine captures, player
 * 2 ($FFF000, kinds 4 and 6) with no button held, player 1 in play (kind
 * 2). The sweeps force: a start button (D7 bits 4-7; once with a score
 * and +$4C that are not 0, which the captures all hold); left, right and
 * both over every kind (the step past the other player's kind, the wraps
 * below 0 and at 8); $FFFD11 set; the other player in states $34-$38
 * (not in play from $36: left skips right); player 1 choosing (A2 =
 * $FFFFEF00), and +$90 not $0C before the panel. The synthetic version
 * byte has bit 7 set on some captures and clear on others.
 *
 * @every 1
 * @device-reads
 * @sweep FFFC22 0 0 --set8 97 12 --set8 4D 05 --setreg D7 80
 * @sweep FFFC22 0 0 --setreg D7 10
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --setreg D7 04
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --setreg D7 08
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --setreg D7 0C
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 FFFD11 01 --setreg D7 0C
 * @sweep FFEF00 0 4 --step 2 --set8 FFEF00 00 --set8 FFEF01 34 --setreg D7 0C
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --setreg A2 FFFFEF00 --setreg A1 FFFFF000 --setreg D7 08
 * @sweep FFFC22 0 0 --set8 91 05
 * @mutant s/(buttons \& 0xF0u)/(buttons \& 0x70u)/
 * @mutant s/(kind \& 0x8000u) != 0u ? 6u/(kind \& 0x8000u) != 0u ? 4u/
 * @mutant s/kind == 8u ? 0u/kind == 10u ? 0u/
 * @mutant s/right = false;//
 * @mutant s/>= STATE_LIMIT) {/> STATE_LIMIT) {/
 * @mutant s/sor2_r8(SAME_KIND_OK) == 0u \&\& //
 * @mutant s/\& 0x80u) == 0u \&\& kind4/\& 0x40u) == 0u \&\& kind4/
 * @mutant s/kind4 == 0x18u/kind4 == 0x10u/
 * @mutant s/names += 8u/names += 16u/
 * @mutant s/0x7E000003u : 0x7E800003u/0x7E800003u : 0x7E800003u/
 * @mutant s/i < 64u; i++) sor2_vdp_data/i < 63u; i++) sor2_vdp_data/
 * @mutant s/(blink \& 0x30u)/(blink \& 0x20u)/
 * @mutant s/0x87D087DAu/0x87D187DAu/
 * @mutant s/+ 0x00FE0000u/+ 0x00FC0000u/
 * @mutant s/sor2_w8(JOINED, 0xFFu);//
 * @mutant s/sor2_w16(self + OBJ_BAR_CELLS, 0x0Cu);//
 * @mutant s/sor2_w16(self + OBJ_LIVES, sor2_r16(START_LIVES));//
 * @mutant s/sor2_w32(self + OBJ_SCORE, 0u);//
 * @mutant s/sor2_w16(self + OBJ_KOS, 0u);//
 * @mutant s/sor2_sound_request(SOUND_SELECT);/sor2_sound_request(0x0436u);/
 * @mutant s/a6 = face + 0x80u;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_player_select(in->a[2], in->a[1], (uint16_t)in->d[7], in->a[6]) == ref->end.a[6];
}

SOR2_PARITY_ENTRY(0x00B5E0u, call, "sor2_player_select", 2u)
