/*
 * $00762C sor2_stage_frame: a main-loop mode handler; its only input is
 * D3.B (the adapter passes the captured one) and its caller reads no
 * register it leaves. Replays run through the frame waits to the return:
 * work RAM, the port writes and the device reads, in order, and the
 * number of waits are compared. @every 24 keeps the captures in Stage 1.
 *
 * D3.B, and the area flow's D6.W, D7.W and A6: on the 68000 they are what
 * the code before each call leaves ($001A18's object pass, the players'
 * and enemies' handlers, the enemy bars), which no lifted callee returns.
 * The D3.B the stage frame passes on are its argument and then what
 * $0077D4 returns ($D9 while a player's state is below $36); captures at
 * $007676 and $00769A show the 68000's D3.B differs there ($B4, $9C, ...
 * and $00, $FF, $DA, ...). No replay here differs for it: it reaches work
 * RAM only through $0048E6 (an attack frame with no box) and the area
 * ends' handlers ($FFFC32-$FFFC39 get D6.W, D7.W and A6), which no
 * capture took.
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
 * @mutant s/sor2_wait_frames(0u); \(..\) \$007660/sor2_wait_frames(1u); \1 $007660/
 * @mutant s/sor2_player_tick(P1, P2, sor2_r16(P1_BUTTONS), d3)/sor2_player_tick(P1, P2, sor2_r16(P2_BUTTONS), d3)/
 * @mutant s/d3 = sor2_life_step(P2, d3);/d3 = sor2_life_step(P1, d3);/
 * @mutant s/    sor2_enemy_bars();//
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
