/*
 * $008234 sor2_game_end: the game's end, where $008188 goes on after
 * stage $10's last area; input the D3.B $008188 was given (no handler in
 * the loop reads it). $008188's callers read no register it leaves; work
 * RAM, the port writes and the sound requests are compared, through the
 * frame waits, to the return after the ending's mode $FFFC00 = $1C.
 * 2p-ab-brawl runs it once, at tick 129334.
 *
 * Sweeps: player 1, player 2 or both already entering initials (state
 * $3C); both in a state above $32 (blanked, state 0: no fade, no loop),
 * or player 1 only; player 2's buttons A ($FFFC71 = $20, held in every
 * frame of the replay: its initials end early).
 *
 * @through-waits
 * @from 129300
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFEF01 3C
 * @sweep FFFC22 0 0 --set8 FFF001 3C
 * @sweep FFFC22 0 0 --set8 FFEF01 34 --set8 FFF001 34
 * @sweep FFFC22 0 0 --set8 FFEF01 34
 * @sweep FFFC22 0 0 --set8 FFFC71 20
 * @mutant s/if ((sor2_r16(PLAYER1) | sor2_r16(PLAYER2)) != 0u) {/if (sor2_r16(PLAYER1) != 0u) {/
 * @mutant s/} while ((sor2_r16(PLAYER1) | sor2_r16(PLAYER2)) != 0u);/} while (sor2_r16(PLAYER1) != 0u);/
 * @mutant s/MODE_ENDING = 0x1Cu,/MODE_ENDING = 0x1Eu,/
 * @mutant s/sor2_fade_in(FADE_COLOURS, 0u, 0x0Fu, 4u);/sor2_fade_in(FADE_COLOURS, 0u, 0x0Fu, 3u);/
 * @mutant s/sor2_fade_in(FADE_COLOURS, 0u, 0x0Fu, 4u);/sor2_fade_in(FADE_COLOURS, 0u, 0x1Fu, 4u);/
 * @mutant s/r.d7 = sor2_r16(P2_BUTTONS);/r.d7 = sor2_r16(P1_BUTTONS);/
 * @mutant s/    sor2_end_initials_start(PLAYER2);//
 * @mutant s/r = sor2_player_tick(PLAYER2, PLAYER1, r.d7, r);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_game_end((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x008234u, call, "sor2_game_end", 0u)
