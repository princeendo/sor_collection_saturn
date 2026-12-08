/*
 * $00A252 sor2_area_setup_00a252 ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $0448. No register inputs. $00910C's
 * callers read no register it leaves. Work RAM, the sound requests and
 * VDP writes are compared, through the frame waits.
 *
 * @through-waits
 * @every 1
 * @from 119216
 * @mutant s/sor2_sound_request(0x0448u);/sor2_sound_request(0x0449u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor2_area_setup_00a252();
    return true;
}

SOR2_PARITY_ENTRY(0x00A252u, call, "sor2_area_setup_00a252", 0u)
