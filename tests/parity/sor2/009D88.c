/*
 * $009D88 sor2_area_setup_009d88 ($0098DC's handler, through $00910C's
 * jump at $009382): the scroll locks cleared, the sound $0105, $FFFC68 =
 * $0602, then the tail $00A482. Inputs: the caller's D3.B and $00910C's
 * A6 (the area's palette). $00910C's callers read no register it leaves.
 * Work RAM, the sound requests and VDP writes are compared, through the
 * frame waits.
 *
 * @through-waits
 * @through-dma
 * @every 1
 * @from 81991
 * @mutant s/sor2_sound_request(0x0105u);/sor2_sound_request(0x0106u);/
 * @mutant s/0x0602u/0x0604u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009d88((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009D88u, call, "sor2_area_setup_009d88", 0u)
