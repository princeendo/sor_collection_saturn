/*
 * $00A0EC sor2_area_setup_00a0ec ($0098DC's handler, through $00910C's
 * jump at $009382): the jump to the tail $00A482 alone. Inputs: the
 * caller's D3.B and $00910C's A6 (the area's palette). $00910C's callers
 * read no register it leaves. Work RAM, the sound requests and VDP
 * writes are compared, through the frame waits.
 *
 * @through-waits
 * @every 1
 * @from 60146
 * @mutant s/^void sor2_area_setup_00a0ec(uint8_t d3, uint32_t palette) {/void sor2_area_setup_00a0ec(uint8_t d3, uint32_t palette) { return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a0ec((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A0ECu, call, "sor2_area_setup_00a0ec", 0u)
