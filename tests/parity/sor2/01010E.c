/*
 * $01010E sor2_duel_frame: a main-loop mode handler; its only input is
 * D3.B (the adapter passes the captured one) and its caller reads no
 * register it leaves. Replays run through the frame waits to the return:
 * work RAM, the port writes and the device reads, in order, and the
 * number of waits are compared. The duel route calls it 1,575 times from
 * tick 1986; @every 3 takes 512 of them.
 *
 * Registers: see the file's comment (sor2_duel_frame.c).
 *
 * Sweeps: the wait for start ($FFFC3F; start pressed by either player),
 * the buttons masked ($FFFD14), both players out of play (state $32),
 * the timer's frames byte at 3 (it reaches 0: the timer redrawn), the
 * timer stopped, the type $6C objects' timer $FFFC4C running ($007B20).
 *
 * No mutant drops $0101FA (sor2_duel_walls): it does nothing but on stage
 * $0C, which the duel route does not play. None changes the $DA left in
 * D3.B after a player's bar: a mutant to $D9 is not rejected, so on the
 * duel route nothing reads that bit; which callee reads D3.B in a duel
 * is not established.
 *
 * Not checked here: the set-up (tick 1986, $FFFC02 bit 7 clear; @from
 * 1990 leaves it out), a player down (the winner's letters, then
 * $010582: 120 frames and the fade) and the time out ($010556): no
 * capture reaches them and no sweep here forces them.
 *
 * @route duel
 * @from 1990
 * @every 3
 * @through-waits
 * @sweep FFFC22 0 0 --set8 FFFC3F FF --set8 FFFC09 00 --set8 FFFC0B 00
 * @sweep FFFC22 0 0 --set8 FFFC3F FF --set8 FFFC09 80 --set8 FFFC0B 00
 * @sweep FFFC22 0 0 --set8 FFFC3F FF --set8 FFFC09 00 --set8 FFFC0B 80
 * @sweep FFFC22 0 0 --set8 FFFD14 01 --set8 FFFC6E FF --set8 FFFC6F FF --set8 FFFC70 FF --set8 FFFC71 FF
 * @sweep FFFC22 0 0 --set8 FFEF00 00 --set8 FFEF01 32 --set8 FFF000 00 --set8 FFF001 32
 * @sweep FFFC22 0 0 --set8 FFFC3D 03 --set8 FFFC3E 00
 * @sweep FFFC22 0 0 --set8 FFFC3E FF
 * @sweep FFFC22 0 0 --set8 FFFC4C 05
 * @mutant s/if ((flags \& MODE_SET_UP) == 0u) {/if ((flags \& MODE_SET_UP) != 0u) {/
 * @mutant s/if (sor2_r8(ROUND_OVER) != 0u) {/if (sor2_r8(ROUND_OVER) == 0u) {/
 * @mutant s/sor2_r16(FRAMES) + 1u/sor2_r16(FRAMES) + 2u/
 * @mutant s/b \&= 0xBFBFu;/b \&= 0xBFFFu;/
 * @mutant s/r.d7 = buttons(P2_BUTTONS);/r.d7 = buttons(P1_BUTTONS);/
 * @mutant s/STATE_PLAYING = 0x32u/STATE_PLAYING = 0x33u/
 * @mutant s/TIMER_STEP = 0x0101F6u/TIMER_STEP = 0x0076EAu/
 * @mutant s/if (sor2_r8(TIMER + 1u) != 0u) return;/if (sor2_r8(TIMER + 1u) == 0u) return;/
 * @mutant s/sor2_w16(SCRIPT + 0x1Eu, 0x1000u);/sor2_w16(SCRIPT + 0x1Eu, 0x0800u);/
 * @mutant s/sor2_w8(ROUND_OVER, 0u);/sor2_w8(ROUND_OVER, 1u);/
 * @mutant s/sor2_sound_request(2u);/sor2_sound_request(3u);/
 * @mutant s/    sor2_type6c_timer();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_duel_frame((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01010Eu, call, "sor2_duel_frame", 2u)
