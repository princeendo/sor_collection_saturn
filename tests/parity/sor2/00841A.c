/*
 * $00841A sor2_area_end_glide: the caller's D3.B. Its caller reads no
 * register it leaves. The route calls it once (stage word $06, area
 * $14). Replays run through the frame waits to the return (the glide,
 * then $008452's walk off and the fade); work RAM, the port writes and
 * the number of waits are compared.
 *
 * The capture fires at $00841A on each pass of the loop (292 on the
 * route, ticks 59632-59923). With $003510 lifted (sor2_bg_scrolls.c)
 * the replays differ only in $FFFC32-$FFFC39, the D6/D7/A6 the fade
 * $008812 keeps (D-121): here A6 = $FFEC86 and D6.W = $xx80 on the
 * 68000, which the $00845C lift passes as $FFEC80 and $FFFF; nothing
 * reads them, so @dead leaves them out.
 *
 * The sweeps: the glide already negative at the start ($008452 at once);
 * both players' buttons right held ($0800), which the walk state
 * $00BD06 reads where the loop does not clear them.
 *
 * @every 1
 * @from 59600
 * @through-waits
 * @dead $FFFC32 $FFFC39
 * @sweep FFFC22 0 0 --set8 FFFC74 80
 * @sweep FFFC22 0 0 --set8 FFFC6E 08 --set8 FFFC70 08
 * @mutant s/while ((sor2_r32(GLIDE) \& 0x80000000u) == 0u)/while ((sor2_r32(GLIDE) \& 0x40000000u) == 0u)/
 * @mutant s/sor2_w16(BUTTONS1, 0u);//
 * @mutant s/sor2_w16(BUTTONS2, 0u);//
 * @mutant s/if (x != 0u) sor2_w32/if (x == 0u) sor2_w32/
 * @mutant s/sor2_r32(GLIDE) - 0x1000u/sor2_r32(GLIDE) - 0x0800u/
 * @mutant s/sor2_w32(GLIDE, 0xFFFFFFFFu);/sor2_w32(GLIDE, 0xFFFFFFFEu);/
 * @mutant s/sor2_area_walk_off_sound(d3, 0u);/sor2_area_walk_off(d3, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_end_glide((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00841Au, call, "sor2_area_end_glide", 2u)
