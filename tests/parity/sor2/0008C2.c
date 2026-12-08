/*
 * $0008C2 sor2_demo_pad_feed: one pad's frame of the attract demo, A1 the
 * pad, A2 its playback state, A3 its stream table, as $00089E sets them
 * (the BSR at $0008B2 for pad 1, the fall into it for pad 2); its caller
 * reads no register it leaves. The route attract-idle (power on, no
 * input) plays the demo from tick 5193; the pads are fed from 5502, two
 * calls a frame (about 3,130 to the stream's end at 7066): @every 6.
 * Pad 2 has no stream in demo 0 (the long at $001206 is 0), so its
 * captures take the empty-stream path.
 *
 * Sweeps: player 1's stream at its end ($FF at offset $010A, one frame
 * left: the next mode $28 and $FFFD10 cleared); start held on pad 1 (it
 * stays); demo 1 ($FFFD28 = 4: pad 2's stream is the long at $00120A);
 * start held on pad 2 and pressed on both (bit 7 of the held and pressed
 * bytes is kept on every path).
 *
 * @route attract-idle
 * @from 5500
 * @every 6
 * @sweep FFFC22 0 0 --set8 FFFD21 01 --set8 FFFD22 01 --set8 FFFD23 0A
 * @sweep FFFC22 0 0 --set8 FFFC08 80
 * @sweep FFFC22 0 0 --set8 FFFD29 04
 * @sweep FFFC22 0 0 --set8 FFFC09 80 --set8 FFFC0A 80 --set8 FFFC0B 80
 * @mutant s/if (stream == 0u) {/if (stream != 0u) {/
 * @mutant s/if (left != 0u) {/if (left == 0u) {/
 * @mutant s/(uint16_t)(offset + 2u)/(uint16_t)(offset + 4u)/
 * @mutant s/if (buttons == DEMO_END) {/if (buttons == 0xFEu) {/
 * @mutant s/(before ^ buttons) \& buttons/(before ^ buttons)/
 * @mutant s/sor2_w16(GAME_MODE, MODE_DEMO_OVER);/sor2_w16(GAME_MODE, 0x0024u);/
 * @mutant s/sor2_w8(pad, (uint8_t)(sor2_r8(pad) \& 0x80u));/sor2_w8(pad, 0u);/
 * @mutant s/sor2_w8(pad + 1u, (uint8_t)(sor2_r8(pad + 1u) \& 0x80u));/sor2_w8(pad + 1u, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_demo_pad_feed(in->a[1], in->a[2], in->a[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0008C2u, call, "sor2_demo_pad_feed", 2u)
