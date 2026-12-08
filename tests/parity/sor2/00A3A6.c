/*
 * $00A3A6 sor2_area_setup_00a3a6 ($0098DC's handler, through $00910C's
 * jump at $009382): the duel's area $0A ($FFFD12 = $0A): $FFE7B0-$FFEBAF
 * cleared, the scroll locks set ($FFFC40 = 0, $FFFC41 = $FF), $FF9800-
 * $FF9FFF filled with D2 (512 longs), $FFFC72 cleared and $FFFC74 =
 * $FFFF, the sound $010D, the display on ($00A268), $FFFC68 = $0A22, then
 * the tail $00A482. Inputs: the caller's D3.B, $00910C's A6 (the area's
 * palette) and D2, the long $00910C leaves. $00910C's callers read no
 * register it leaves. Work RAM, the sound requests and VDP writes are
 * compared, through the frame waits. Captured on the new route
 * duel-stage-0a (duel.txt with the duel's stage option moved to $0A, Left
 * three times): no other route picks area $0A.
 *
 * D2 is $00910C's (sor2_area_setup passes it): its low word is $FFFF for
 * this area (the planes' draw $0017D0 ends its DBRA there); its upper word
 * is what reached $00910C or its frame waits' linked placement ($01101A)
 * left: $0000 on the duel's start, $0108 on the next round's (the
 * winner's letters $0102CA), or a held object's Y. The captures have
 * $0000FFFF and $0108FFFF; the sweeps set the upper word to $0000, $0108
 * and $00AE (a Y seen at tick 21423).
 *
 * No mutants on the clearing of $FFE7B0-$FFEBAF or on $FFFC74 = $FFFF:
 * the tail's background passes for this area write the line table there
 * and use $FFFC74 as their work long before the replay ends, so both
 * mutants (and a sweep that set the table's first and last bytes) change
 * nothing.
 *
 * @through-waits
 * @through-dma
 * @route duel-stage-0a
 * @every 1
 * @from 1990
 * @sweep FFFC22 0 0 --setreg D2 0000FFFF
 * @sweep FFFC22 0 0 --setreg D2 0108FFFF
 * @sweep FFFC22 0 0 --setreg D2 00AEFFFF
 * @mutant s/sor2_sound_request(0x010Du);/sor2_sound_request(0x010Eu);/
 * @mutant s/    sor2_vdp_display_on();/    (void)0;/
 * @mutant s/sor2_w8(0xFFFFFC41u, 0xFFu);/sor2_w8(0xFFFFFC41u, 1u);/
 * @mutant s/sor2_w16(0xFFFFFC68u, 0x0A22u);/sor2_w16(0xFFFFFC68u, 0x0A23u);/
 * @mutant s/i < 0x200u; i++) sor2_w32(0xFFFF9800u + 4u \* i, d2);/i < 0x1FFu; i++) sor2_w32(0xFFFF9800u + 4u * i, d2);/
 * @mutant s/sor2_w32(0xFFFF9800u + 4u \* i, d2);/sor2_w32(0xFFFF9800u + 4u * i, d2 \& 0xFFFFu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a3a6((uint8_t)in->d[3], in->a[6], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A3A6u, call, "sor2_area_setup_00a3a6", 0u)
