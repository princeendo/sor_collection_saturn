/*
 * $0099FC sor2_area_setup_0099fc ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $0102, then the stage script's timer
 * $FFFA40 = $E0 (it falls into $009A0E). No register inputs. $00910C's
 * callers read no register it leaves. Work RAM, the sound requests and
 * VDP writes are compared, through the frame waits.
 *
 * @through-waits
 * @every 1
 * @from 89884
 * @mutant s/sor2_sound_request(0x0102u);/sor2_sound_request(0x0103u);/
 * @mutant s/sor2_w16(SCRIPT_TIMER, 0x00E0u);/sor2_w16(SCRIPT_TIMER, 0x00E1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor2_area_setup_0099fc();
    return true;
}

SOR2_PARITY_ENTRY(0x0099FCu, call, "sor2_area_setup_0099fc", 0u)
