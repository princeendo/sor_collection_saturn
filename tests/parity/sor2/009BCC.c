/*
 * $009BCC sor2_area_setup_009bcc ($0098DC's handler, through $00910C's
 * jump at $009382): the stage script's timer $FFFA40 = $E0. No register
 * inputs. $00910C's callers read no register it leaves. Work RAM, the
 * sound requests and VDP writes are compared, through the frame waits.
 *
 * @through-waits
 * @every 1
 * @from 66551
 * @mutant s/sor2_w16(SCRIPT_TIMER, 0x00E0u);/sor2_w16(SCRIPT_TIMER, 0x00E1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor2_area_setup_009bcc();
    return true;
}

SOR2_PARITY_ENTRY(0x009BCCu, call, "sor2_area_setup_009bcc", 0u)
