/*
 * $00762C sor2_stage_frame: a main-loop mode handler; its only input is
 * D3.B (the adapter passes the captured one) and its caller reads no
 * register it leaves. Replays run through the frame waits to the return:
 * work RAM, the port writes and the device reads, in order, and the
 * number of waits are compared. @every 24 keeps the captures in Stage 1.
 *
 * D3.B, and the area flow's D6.W, D7.W and A6: on the 68000 they are what
 * the code before each call leaves. The callees return them (sor2_left_t)
 * and the stage frame threads them: $001A18 (A6 the sprite queue end, D6
 * $FFFF after the object pass), D7 the buttons, $00D6C8 by way of $00B4CC
 * (D6 from the Y move's wall test, D7 = $FFFC44 * 8), $0077D4 (D3), the
 * last $00EDDC of $00DD8A (D3, D6, D7), the bars $001DAE (D3, D7, A6) and
 * the draws of $00385C and $003162. Not modelled: what the players',
 * enemies' and items' state handlers and $0053EA leave in D3, and what an
 * enemy handler leaves in D6, D7 and A6 (the palette handlers $01446A,
 * $014A42, $014E16 set A6). The area ends' handlers store D6.W, D7.W and
 * A6 at $FFFC32-$FFFC39; no capture here took one (the host whole-game
 * run tests/parity/sor2_native_run.sh does).
 *
 * Sweeps: the continue screen ($FFFC3F; A pressed with continues and
 * credits to count, on whichever console the synthetic version answers;
 * start pressed), player 1 out alone, player 1 in state $32, the timer's
 * frames byte at 1 and at 0, the timer stopped.
 *
 * Not checked here (the harness cannot replay them):
 *  - the set-up ($007BD8, $FFFC02 bit 7 clear): it makes more than the
 *    reference's 4,096 logged port accesses (it stops in $0017D0's
 *    writes) and waits for VBlank to clear $FFFC54 bit 0, which
 *    through-waits does not. Checked once out of the suite with a scratch
 *    runner (a 262,144-entry log, $FFFC54 bit 0 cleared at each wait, a
 *    200,000,000-instruction limit): 128 of 128 replays with $FFFC02 = $14
 *    pass, and the set-up mutants listed in the commit are rejected there;
 *  - the game over ($007AA4, both players out): its 300 frames pass the
 *    reference's 1,000,000-instruction limit (98 of 128 unsupported); the
 *    scratch runner passes 8 of 8;
 *  - the time over ($007986, the timer at 0): the players' state 6
 *    ($00BBA0) it sets is outside the slice.
 *
 * @every 24
 * @device-reads
 * @through-waits
 * @sweep FFFC22 0 0 --set8 FFFC3F FF
 * @sweep FFFC22 0 0 --set8 FFFC3F FF --set8 FFFC09 40 --set8 FFEF4D 03 --set8 FFEF4F 02
 * @sweep FFFC22 0 0 --set8 FFFC3F FF --set8 FFFC0B 40 --set8 FFF04D 01 --set8 FFF04F 0C
 * @sweep FFFC22 0 0 --set8 FFFC3F FF --set8 FFFC09 80
 * @sweep FFFC22 0 0 --set8 FFFC3F FF --set8 FFFC0B 80
 * @sweep FFFC22 0 0 --set8 FFEFA4 80
 * @sweep FFFC22 0 0 --set8 FFEF01 32
 * @sweep FFFC22 0 0 --set8 FFFC3D 01 --set8 FFFC3E 00
 * @sweep FFFC22 0 0 --set8 FFFC3D 00 --set8 FFFC3E 00
 * @sweep FFFC22 0 0 --set8 FFFC3E FF
 * @mutant s/if ((flags \& MODE_SET_UP) == 0u) {/if ((flags \& MODE_SET_UP) != 0u) {/
 * @mutant s/MODE_SET_UP = 0x80u/MODE_SET_UP = 0x40u/
 * @mutant s/if (sor2_r8(CONTINUE) != 0u) {/if (sor2_r8(CONTINUE) == 0u) {/
 * @mutant s/sor2_r16(FRAMES) + 1u/sor2_r16(FRAMES) + 2u/
 * @mutant s/OBJ_STATE) == STATE_OUT ||/OBJ_STATE) != STATE_OUT ||/
 * @mutant s/play_objects(sor2_wait_frames_left(0u, entry))/play_objects(sor2_wait_frames_left(1u, entry))/
 * @mutant s/r.d7 = sor2_r16(P1_BUTTONS);/r.d7 = sor2_r16(P2_BUTTONS);/
 * @mutant s/r.d3 = sor2_life_step(P2, r.d3);/r.d3 = sor2_life_step(P1, r.d3);/
 * @mutant s/    r = sor2_enemy_bars(r);//
 * @mutant s/STATE_PLAYING \&\& sor2_r16(P2/STATE_PLAYING || sor2_r16(P2/
 * @mutant s/if (sor2_r8(TIMER_STOP) != 0u) return;/if (sor2_r8(TIMER_STOP) == 0u) return;/
 * @mutant s/if (sor2_r16(TIMER) == 0u) {/if (sor2_r16(TIMER) != 0u) {/
 * @mutant s/step\[1\], \&x/step[0], \&x/
 * @mutant s/if (sor2_r8(TIMER + 1u) != 0u) return;/if (sor2_r8(TIMER + 1u) == 0u) return;/
 * @mutant s/(P1 + OBJ_LIVES) \& 0x8000u) == 0u \&\& (sor2_dev_read(VERSION, 1u) \& VERSION_EXPORT) == 0u/(P1 + OBJ_LIVES) \& 0x8000u) == 0u \&\& (sor2_dev_read(VERSION, 1u) \& VERSION_EXPORT) != 0u/
 * @mutant s/bcd_add(sor2_r8(TALLY + (uint32_t)i), step\[i\]/bcd_add(sor2_r8(TALLY + (uint32_t)i), step[0]/
 * @mutant s/0x2Fu + sor2_r16(FONT_BASE)/0x2Eu + sor2_r16(FONT_BASE)/
 * @mutant s/0x50300003u, 0x503E0003u/0x50300003u, 0x503C0003u/
 * @mutant s/if ((sor2_r8(P2_PRESSED) \& 0x80u) == 0u) return;/if ((sor2_r8(P2_PRESSED) \& 0x80u) != 0u) return;/
 * @mutant s/sor2_sound_request(2u);/sor2_sound_request(3u);/
 * @mutant s/sor2_w8(CONTINUE, 0u);/sor2_w8(CONTINUE, 1u);/
 * @mutant s/script_object(0x0780u, 0x00A0u, 0u,/script_object(0x0780u, 0x00A0u, 1u,/
 * @mutant s/0x0100u, 0x0050u, 0u); }/0x0100u, 0x0051u, 0u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_stage_frame((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00762Cu, call, "sor2_stage_frame", 0u)
