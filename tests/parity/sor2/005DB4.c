/*
 * $005DB4 sor2_demo_frame: the attract demo's mode handler (mode $08);
 * its only input is D3.B (the adapter passes the captured one) and its
 * caller reads no register it leaves. Replays run through the frame
 * waits to the return: work RAM, the port writes and the device reads,
 * in order, and the number of waits are compared. The route attract-idle
 * (power on, no input) plays the demo from tick 5193 to 7066: 1,567
 * calls (the set-up's call spans its own frame waits); @every 3 spreads
 * 512 captures over them.
 *
 * Registers: as sor2_stage_frame's (tests/parity/sor2/00762C.c).
 *
 * Sweeps: the set-up ($FFFC02 bit 7 clear; the captured call's own one
 * at tick 5193 is not taken by @every 3), start pressed by either
 * player, both players out of play (state $36) and both at $32 (still
 * playing here: the stage frame's limit is $32), the timer's frames byte
 * at 1 (it reaches 0: the timer redrawn), the timer stopped.
 *
 * No mutant swaps player 2's buttons: demo 0 has player 2 out of the
 * game (lives $FFFF, no stream), so nothing reads them on this route.
 *
 * Not checked here: the time over ($007986, the timer at 0): the
 * players' state 6 ($00BBA0) its play frames reach is outside the
 * slice, as in 00762C.c.
 *
 * @route attract-idle
 * @from 5190
 * @every 3
 * @through-waits
 * @through-dma
 * @sweep FFFC22 0 0 --set8 FFFC02 00
 * @sweep FFFC22 0 0 --set8 FFFC09 80
 * @sweep FFFC22 0 0 --set8 FFFC0B 80
 * @sweep FFFC22 0 0 --set8 FFEF00 00 --set8 FFEF01 36 --set8 FFF000 00 --set8 FFF001 36
 * @sweep FFFC22 0 0 --set8 FFEF00 00 --set8 FFEF01 32 --set8 FFF000 00 --set8 FFF001 32
 * @sweep FFFC22 0 0 --set8 FFFC3D 01 --set8 FFFC3E 00
 * @sweep FFFC22 0 0 --set8 FFFC3E FF
 * @mutant s/if ((flags \& MODE_SET_UP) == 0u) {/if ((flags \& MODE_SET_UP) != 0u) {/
 * @mutant s/sor2_r16(FRAMES) + 1u/sor2_r16(FRAMES) + 2u/
 * @mutant s/sor2_w16(SCREEN_MODE, MODE_TITLE);/sor2_w16(SCREEN_MODE, 0x0008u);/
 * @mutant s/(sor2_r8(P2_PRESSED) \& 0x80u) != 0u) {/(sor2_r8(P2_PRESSED) \& 0x40u) != 0u) {/
 * @mutant s/STATE_PLAYING = 0x36u/STATE_PLAYING = 0x32u/
 * @mutant s/if (sor2_r8(TIMER_STOP) != 0u) return;/if (sor2_r8(TIMER_STOP) == 0u) return;/
 * @mutant s/TIMER_STEP = 0x005E64u/TIMER_STEP = 0x0101F6u/
 * @mutant s/if (sor2_r8(TIMER + 1u) != 0u) return;/if (sor2_r8(TIMER + 1u) == 0u) return;/
 * @mutant s/r.d7 = sor2_r16(P1_BUTTONS);/r.d7 = sor2_r16(P2_BUTTONS);/
 * @mutant s/sor2_w16(P1 + OBJ_LIVES, 2u);/sor2_w16(P1 + OBJ_LIVES, 3u);/
 * @mutant s/DEMO_KINDS + index + 2u/DEMO_KINDS + index/
 * @mutant s/sor2_w16(0xFFFFFC6Au, 4u);/sor2_w16(0xFFFFFC6Au, 2u);/
 * @mutant s/sor2_w16(state + 2u, 2u);/sor2_w16(state + 2u, 0u);/
 * @mutant s/0x50B20003u, 0x87F4u/0x50B20003u, 0x87F0u/
 * @mutant s/sor2_w8(DEMO_PLAYING, 0xFFu);/sor2_w8(DEMO_PLAYING, 0x01u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_demo_frame((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x005DB4u, call, "sor2_demo_frame", 0u)
