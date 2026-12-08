/*
 * $00A2CC sor2_area_setup_00a2cc ($0098DC's handler, through $00910C's
 * jump at $009382): the duel's stage option 4 area: the line scroll
 * table cleared, 20 longs cleared from $00910C's A1 (the end of the
 * area's third unpacked stream), $FFFC72, $FFFC66 and $FFFC74 cleared,
 * the scroll locks set, the sound $0116, the display on ($00A268),
 * $FFFC68 cleared, then the tail $00A482. Inputs: the caller's D3.B,
 * $00910C's A6 (the area's palette) and A1 (sor2_area_setup passes the
 * unpacker's end). $00910C's callers read no register it leaves. Work
 * RAM, the sound requests and VDP writes are compared, through the frame
 * waits. Captured on the new route duel-stage-04 (duel.txt with the
 * duel's stage option moved twice, $FFFD12 = 4): no other route picks it.
 * The route's A1 points past the unpacked data at zeros, so the sweep
 * points A1 into the unpacked data ($FF0100) to check how many longs are
 * cleared. No mutant on the line scroll table: the frames of the tail's
 * fade-in write it again before the return (a mutant writing 1 there is
 * not rejected).
 *
 * @through-waits
 * @through-dma
 * @route duel-stage-04
 * @every 1
 * @sweep FFFC22 0 0 --setreg A1 00FF0100
 * @from 1990
 * @mutant s/sor2_sound_request(0x0116u);/sor2_sound_request(0x0117u);/
 * @mutant s/i < 0x14u; i++)/i < 0x13u; i++)/
 * @mutant s/sor2_w32(a1 + 4u \* i, 0u);/sor2_w32(a1 + 4u * i, 1u);/
 * @mutant s/sor2_w16(0xFFFFFC66u, 0u);/sor2_w16(0xFFFFFC66u, 1u);/
 * @mutant s/sor2_w32(0xFFFFFC74u, 0u);/sor2_w32(0xFFFFFC74u, 1u);/
 * @mutant s/sor2_w8(0xFFFFFC40u, 0xFFu);/sor2_w8(0xFFFFFC40u, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a2cc((uint8_t)in->d[3], in->a[6], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A2CCu, call, "sor2_area_setup_00a2cc", 0u)
