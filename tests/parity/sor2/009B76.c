/*
 * $009B76 sor2_area_setup_009b76 ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $044A; the palette's colour at +$20 to
 * CRAM 0 and $FFEC00; then the area's palette into the palette buffer at
 * level 0 ($0018D0, offset $40, $20 colours). Input: $00910C's A6 (the
 * area's palette). $00910C's callers read no register it leaves. Work
 * RAM, the sound requests and VDP writes are compared, through the frame
 * waits.
 *
 * @through-waits
 * @every 1
 * @from 101477
 * @mutant s/sor2_sound_request(0x044Au);/sor2_sound_request(0x044Bu);/
 * @mutant s/palette + 0x20u, 2u/palette + 0x22u, 2u/
 * @mutant s/sor2_fade_palette(palette, 0x40u, 0u, 0x1Fu);/sor2_fade_palette(palette, 0x40u, 1u, 0x1Fu);/
 * @mutant s/sor2_vdp_ctrl32(0xC0000000u);/sor2_vdp_ctrl32(0xC0020000u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009b76(in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009B76u, call, "sor2_area_setup_009b76", 0u)
