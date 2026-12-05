/*
 * $022F34 sor2_intro_frame: no register inputs; its caller reads none.
 * Work RAM, the port writes and the device reads (the version, in
 * $0015F4), in order, are compared. The intro runs before Stage 1 (route
 * ticks 300 on): the first capture is its start, the rest are its
 * frames. Every replay ends at the first frame wait: a frame's is
 * $001A18's, after $FFFC02 and the count $FFFC2A; the start's is inside
 * $02325E's $00F6D0, after the display turned off, the VDP's registers,
 * the screen cleared and the state cleared. The work after the waits
 * (the buttons, the objects, the text and the steps) is not checked by
 * replay; its callees have their own specs. The sweep turns the display
 * on (bit 6 of $FFFDF7) for the start, which finds it off.
 *
 * @from 300
 * @every 1
 * @device-reads
 * @sweep FFFDF6 0 0 --or8 FFFDF7 40
 * @mutant s/(uint8_t)(flags | MODE_STARTED)/flags/
 * @mutant s/    sor2_w16(FRAME_COUNT, (uint16_t)(sor2_r16(FRAME_COUNT) + 1u));//
 * @mutant s/    sor2_wait_frames(0u);/    sor2_wait_vblank();/
 * @mutant s/(sor2_r8(MODE2_COPY + 1u) \& ~DISPLAY_ON)/sor2_r8(MODE2_COPY + 1u)/
 * @mutant s/    sor2_clear_screen();//
 * @mutant s/    sor2_vdp_init_regs();//
 * @mutant s/    sor2_w8(0xFFFF910Cu, 0xFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_intro_frame();
    return true;
}

SOR2_PARITY_ENTRY(0x022F34u, call, "sor2_intro_frame", 0u)
