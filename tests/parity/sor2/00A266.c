/*
 * $00A266 sor2_area_setup_00a266 ($0098DC's handler, through $00910C's
 * jump at $009382): nothing (an RTS). No register inputs. $00910C's
 * callers read no register it leaves. Work RAM, the sound requests and
 * VDP writes are compared, through the frame waits.
 *
 * No mutants: the handler is an RTS and has no line to change.
 *
 * @through-waits
 * @every 1
 * @from 123954
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor2_area_setup_00a266();
    return true;
}

SOR2_PARITY_ENTRY(0x00A266u, call, "sor2_area_setup_00a266", 0u)
