/*
 * $009F26 sor2_area_setup_009f26 ($0098DC's handler, through $00910C's
 * jump at $009382): the jump to the tail $00A482 alone. Inputs: the
 * caller's D3.B and $00910C's A6 (the area's palette). $00910C's callers
 * read no register it leaves. Work RAM, the sound requests and VDP
 * writes are compared, through the frame waits.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 28297
 * @mutant s/^void sor2_area_setup_009f26(uint8_t d3, uint32_t palette) {/void sor2_area_setup_009f26(uint8_t d3, uint32_t palette) { return;/
 * @mutant s/^void sor2_area_setup_009f26(uint8_t d3, uint32_t palette) {/void sor2_area_setup_009f26(uint8_t d3, uint32_t palette) { palette += 32u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009f26((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009F26u, call, "sor2_area_setup_009f26", 0u)
