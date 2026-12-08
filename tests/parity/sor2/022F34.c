/*
 * $022F34 sor2_intro_frame: no register inputs; its caller reads none.
 * Work RAM, the port writes and the device reads (the version, in
 * $0015F4), in order, are compared. The intro runs before Stage 1 (route
 * ticks 300 on): the first capture is its start, the rest are its
 * frames. Replays run through the frame waits (@through-waits; the
 * graphics loads' waits for the queued DMA clear it, @through-dma) to
 * the return, so the buttons, the objects, the story text and the steps
 * are compared too. The version reads answer an export console
 * (@export-console), as in $02391E's spec: the story text's Japanese
 * set-up and kanji writer are outside the slice. The first sweep turns the display on (bit 6 of
 * $FFFDF7) for the start, which finds it off. The route leaves the intro
 * in step 2 (the button), so sweeps set the later steps ($FFFC44, with
 * the scene timer $FF910E 0 or not, the text done $FF9112 or not) on its
 * frames: 3 and 4 when the timer is 0, 3 before the text is done, and 5
 * with the timer running (when it is 0, step 5 calls the fade out
 * $023014 that no route reaches).
 *
 * @from 300
 * @every 1
 * @device-reads
 * @export-console
 * @through-waits
 * @through-dma
 * @sweep FFFDF6 0 0 --or8 FFFDF7 40
 * @sweep FFFC44 0 0 --set8 FFFC44 00 --set8 FFFC45 03 --set8 FF9112 FF --set8 FF910E 00 --set8 FF910F 00 --set8 FFFC09 00 --set8 FFFC0B 00
 * @sweep FFFC44 0 0 --set8 FFFC44 00 --set8 FFFC45 03 --set8 FF9112 00 --set8 FF910E 00 --set8 FF910F 00 --set8 FFFC09 00 --set8 FFFC0B 00
 * @sweep FFFC44 0 0 --set8 FFFC44 00 --set8 FFFC45 03 --set8 FF9112 FF --set8 FF910E 00 --set8 FF910F 05 --set8 FFFC09 00 --set8 FFFC0B 00
 * @sweep FFFC44 0 0 --set8 FFFC44 00 --set8 FFFC45 04 --set8 FF910E 00 --set8 FF910F 00 --set8 FFFC09 00 --set8 FFFC0B 00
 * @sweep FFFC44 0 0 --set8 FFFC44 00 --set8 FFFC45 04 --set8 FF910E 01 --set8 FF910F 00 --set8 FFFC09 00 --set8 FFFC0B 00
 * @sweep FFFC44 0 0 --set8 FFFC44 00 --set8 FFFC45 05 --set8 FF910E 00 --set8 FF910F 07 --set8 FFFC09 00 --set8 FFFC0B 00
 * @mutant s/(uint8_t)(flags | MODE_STARTED)/flags/
 * @mutant s/    sor2_w16(FRAME_COUNT, (uint16_t)(sor2_r16(FRAME_COUNT) + 1u));//
 * @mutant s/    sor2_wait_frames(0u);/    sor2_wait_vblank();/
 * @mutant s/(sor2_r8(MODE2_COPY + 1u) \& ~DISPLAY_ON)/sor2_r8(MODE2_COPY + 1u)/
 * @mutant s/    sor2_clear_screen();//
 * @mutant s/    sor2_vdp_init_regs();//
 * @mutant s/    sor2_w8(0xFFFF910Cu, 0xFFu);//
 * @mutant s/if (sor2_r8(SCENE_WAIT) == 0u || /if (/
 * @mutant s/sor2_w16(INTRO_OBJECTS + INTRO_OBJECT_SIZE + OBJ_Y, 0u);//
 * @mutant s/LAST_FADE_PERIOD = 0x8004u/LAST_FADE_PERIOD = 0x8005u/
 * @mutant s/LAST_ANIM = 0x0232FAu/LAST_ANIM = 0x0232FCu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_intro_frame();
    return true;
}

SOR2_PARITY_ENTRY(0x022F34u, call, "sor2_intro_frame", 0u)
