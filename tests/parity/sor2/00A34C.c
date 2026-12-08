/*
 * $00A34C sor2_area_setup_00a34c ($0098DC's handler, through $00910C's
 * jump at $009382): the duel's stage option 8 area: the line scroll
 * table cleared, $FFFC72 cleared and $FFFC74 = $FFFF, the scroll lock
 * $FFFC40 cleared and $FFFC41 set, 512 longs at $FF9800 filled with
 * $00910C's D2, the sound $0106, the display on ($00A268), $FFFC68 =
 * $0200, then the tail $00A482. Inputs: the caller's D3.B, $00910C's A6
 * (the area's palette) and D2. $00910C's callers read no register it
 * leaves. Work RAM, the sound requests and VDP writes are compared,
 * through the frame waits. Captured on the new route duel-stage-08
 * (duel.txt with the duel's stage option moved four times, $FFFD12 = 8):
 * no other route picks it; the route reaches one set-up.
 *
 * D2 is $00910C's (sor2_area_setup passes it): its low word is $FFFF
 * (area 8 draws both planes: $0017D0's DBRA); its upper word is what
 * reached $00910C or its frame waits' linked placement ($01101A) left:
 * $0000 on the duel's start, $0108 on a later round's (the winner's
 * letters $0102CA), or a held object's Y. The capture has $0000FFFF; the
 * sweeps set the upper word to $0000, $0108 and $00AE.
 *
 * @through-waits
 * @through-dma
 * @route duel-stage-08
 * @every 1
 * @from 1990
 * @sweep FFFC22 0 0 --setreg D2 0000FFFF
 * @sweep FFFC22 0 0 --setreg D2 0108FFFF
 * @sweep FFFC22 0 0 --setreg D2 00AEFFFF
 * @mutant s/sor2_sound_request(0x0106u);/sor2_sound_request(0x0116u);/
 * @mutant s/sor2_w16(0xFFFFFC68u, 0x0200u);/sor2_w16(0xFFFFFC68u, 0u);/
 * @mutant s/sor2_w32(PLANE_BUFFER + 4u \* i, d2);/sor2_w32(PLANE_BUFFER + 4u * i, d2 ^ 1u);/
 * @mutant s/i < 0x200u; i++)/i < 0x1FFu; i++)/
 * @mutant s/sor2_w16(0xFFFFFC74u, 0xFFFFu);/sor2_w16(0xFFFFFC74u, 0u);/
 * @mutant s/sor2_w8(0xFFFFFC41u, 0xFFu);/sor2_w8(0xFFFFFC41u, 0u);/
 * @mutant s/sor2_w32(PLANE_BUFFER + 4u \* i, d2);/sor2_w32(PLANE_BUFFER + 4u * i, d2 \& 0xFFFFu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a34c((uint8_t)in->d[3], in->a[6], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A34Cu, call, "sor2_area_setup_00a34c", 0u)
