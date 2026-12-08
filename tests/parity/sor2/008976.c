/*
 * $008976 sor2_stage_clear_last: no registers in; the route's one call,
 * at the end of stage 8. A replay ends at the first frame wait, inside
 * $008D9A (the stage clear $00897E it falls into); work RAM and the port
 * writes up to it are compared. Everything after that wait is the stage
 * clear's, as its spec says.
 *
 * @every 1
 * @from 128900
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFFCFE 00 --set8 FFFCC9 FF
 * @mutant s/sor2_w8(NO_EXTRA_LIVES, 0xFFu);/sor2_w8(NO_EXTRA_LIVES, 0x7Fu);/
 * @mutant s/sor2_w8(NO_INPUT, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    (void)sor2_stage_clear_last();
    return true;
}

SOR2_PARITY_ENTRY(0x008976u, call, "sor2_stage_clear_last", 0u)
