/*
 * $009BA6 sor2_area_setup_009ba6 ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $0102. No register inputs. $00910C's
 * callers read no register it leaves. Work RAM, the sound requests and
 * VDP writes are compared, through the frame waits.
 *
 * @through-waits
 * @every 1
 * @from 110134
 * @mutant s/sor2_sound_request(0x0102u);/sor2_sound_request(0x0103u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor2_area_setup_009ba6();
    return true;
}

SOR2_PARITY_ENTRY(0x009BA6u, call, "sor2_area_setup_009ba6", 0u)
