/*
 * $00093E sor2_vblank_game: no inputs. Its callers (the mode tables at
 * $000490 and $00054A) read no register it leaves; work RAM ($0007C8's
 * pads and the palette cycle) and the bus and VDP port accesses, in order,
 * are compared. The sweeps take the scroll DMAs, the swapped planes, stage
 * 6 section 4, and the palette cycle's countdown, step and pause; the
 * last clears $FFFC4B, which the VBlank handler has set on the route.
 *
 * @every 272
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFFC40 01
 * @sweep FFFC22 0 0 --set8 FFFC41 01
 * @sweep FFFC22 0 0 --set8 FFFC41 80
 * @sweep FFFC22 0 0 --set8 FFFC55 01
 * @sweep FFFC22 0 0 --set8 FFFC42 00 --set8 FFFC43 06 --set8 FFFC44 00 --set8 FFFC45 08
 * @sweep FFFC22 0 0 --set8 FFFC42 00 --set8 FFFC43 06 --set8 FFFC44 00 --set8 FFFC45 06
 * @sweep FFFC22 0 0 --set8 FFFC42 00 --set8 FFFC43 04 --set8 FFFC44 00 --set8 FFFC45 08
 * @sweep FFFC06 0 3 --set8 FFFCFD FF --set8 FFFC3F 00 --set8 FFFC16 00
 * @sweep FFFC06 0 3 --set8 FFFCFD FF --set8 FFFC3F 00 --set8 FFFC16 01
 * @sweep FFFC22 0 0 --set8 FFFCFD FF --set8 FFFC3F 00 --set8 FFFC16 02
 * @sweep FFFC22 0 0 --set8 FFFCFD FF --set8 FFFC3F 01 --set8 FFFC16 00
 * @sweep FFFC22 0 0 --set8 FFFCFD FF --set8 FFFC3F 00 --set8 FFFC16 00 --set8 FFFC4B 00
 * @mutant s/mode3 |= 0x0004u/mode3 |= 0x0008u/
 * @mutant s/if ((hscroll \& 0x80u) != 0u) mode3 |= 0x0001u;//
 * @mutant s/mode3 |= 0x0002u/mode3 |= 0x0020u/
 * @mutant s/== 6u \&\& /== 4u \&\& /
 * @mutant s/+ sor2_r16(SCROLL_FC64)//
 * @mutant s/sor2_vdp_data(sor2_r16(SCROLL_FC22));/sor2_vdp_data(sor2_r16(SCROLL_FC1A));/
 * @mutant s/0x96F595D8u/0x96F695D8u/
 * @mutant s/if (delay > 1u) return;/if (delay > 0u) return;/
 * @mutant s/sor2_w8(PALETTE_DIRTY, 0xFFu);//
 * @mutant s/if (sor2_r8(PADS_FROZEN) != 0u) return;//
 * @mutant s/if ((uint8_t)next == r\[0\])/if ((uint8_t)next == r[1])/
 * @mutant s/i <= r\[3\]/i < r[3]/
 * @mutant s/sext16(step) + 4)/sext16(step) + 3)/
 * @mutant s/sext16(sec) + 2)/sext16(sec))/
 * @mutant s/    sor2_pad_frame();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_vblank_game();
    return true;
}

SOR2_PARITY_ENTRY(0x00093Eu, call, "sor2_vblank_game", 5u)
