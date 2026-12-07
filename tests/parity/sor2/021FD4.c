/*
 * $021FD4 sor2_ending_frame: no inputs; the main loop reads no register
 * it leaves. Replays run through its frame waits to the return: work
 * RAM, the port writes and the number of waits are compared. The sweeps
 * take the set-up (bit 7 of $FFFC02 clear) and each state with its time
 * $FF910E at 0, and state 4 with time left, with and without a button.
 * The device reads (the Z80 bus and VDP status waits of the set-up and
 * the screen clears) get the harness's synthetic answers.
 *
 * @from 131170
 * @every 16
 * @through-waits
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFFC02 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 00 --set8 FF910E 00 --set8 FF910F 00 --set8 FF9140 00 --set8 FF9141 02 --set8 FF9111 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 00 --set8 FF910E 00 --set8 FF910F 00 --set8 FF9140 00 --set8 FF9141 05 --set8 FF9111 00 --set8 FF914E 00 --set8 FF914F 02 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 01 --set8 FF910E 00 --set8 FF910F 00 --set8 FF9111 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 01 --set8 FF9111 FF --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 02 --set8 FF910E 00 --set8 FF910F 00 --set8 FF914E 00 --set8 FF914F 03 --set8 FF9111 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 03 --set8 FF910E 00 --set8 FF910F 00 --set8 FF914E 00 --set8 FF914F 04 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 03 --set8 FF910E 00 --set8 FF910F 00 --set8 FF914E 00 --set8 FF914F 03 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 04 --set8 FF910E 04 --set8 FF910F 74 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 04 --set8 FF910E 04 --set8 FF910F 73 --set8 FFFC09 00 --set8 FFFC0B 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 04 --set8 FF910E 04 --set8 FF910F 73 --set8 FFFC09 00 --set8 FFFC0B 10 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 04 --set8 FF910E 00 --set8 FF910F 05 --set8 FFFC09 00 --set8 FFFC0B 10 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 04 --set8 FF910E 00 --set8 FF910F 05 --set8 FFFC09 0F --set8 FFFC0B 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 04 --set8 FF910E 00 --set8 FF910F 00 --set8 FFFC09 00 --set8 FFFC0B 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 05 --set8 FF910E 00 --set8 FF910F 00 --max 8
 * @sweep FFFC22 0 0 --set8 FFFC45 06 --set8 FF910E 00 --set8 FF910F 00 --max 8
 * @mutant s/if ((flags \& 0x80u) == 0u) {/if ((flags \& 0x40u) == 0u) {/
 * @mutant s/sor2_sound_request(SOUND_ENDING);/sor2_sound_request(0x011Cu);/
 * @mutant s/for (unsigned i = 0; i < 16u; i++)/for (unsigned i = 0; i < 15u; i++)/
 * @mutant s/sor2_w16(STATE, 1u);/sor2_w16(STATE, 2u);/
 * @mutant s/sor2_w16(STATE, 4u);/sor2_w16(STATE, 5u);/
 * @mutant s/>= 0x0474) return;/>= 0x0473) return;/
 * @mutant s/\& 0xF0u) == 0u)/\& 0xF8u) == 0u)/
 * @mutant s/sor2_w16(SCREEN_MODE, MODE_STAGE_END);/sor2_w16(SCREEN_MODE, 0x0024u);/
 * @mutant s/if (sor2_r16(PAGE) == 4u) {/if (sor2_r16(PAGE) == 3u) {/
 * @mutant s/sor2_load_palette(sor2_r32(PIC_PALETTE));//
 * @mutant s/sor2_wait_frames(0u);/sor2_wait_frames(1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_frame();
    return true;
}

SOR2_PARITY_ENTRY(0x021FD4u, call, "sor2_ending_frame", 0u)
