/*
 * $0240FC sor2_story_clear_row: the text row in D0.W. Its callers read
 * no register it leaves. Work RAM, the port writes and the version
 * reads, in order, are compared. The version reads answer an export
 * console (@export-console): the Japanese path is outside the slice and
 * not checked. Its calls are on the continue-gameover route.
 *
 * @route continue-gameover
 * @from 23280
 * @every 1
 * @device-reads
 * @export-console
 * @mutant s/BLANK_LINE = 0x024158u/BLANK_LINE = 0x024159u/
 * @mutant s/PLANE_ROW = 0x80u/PLANE_ROW = 0x40u/
 * @mutant s/TEXT_PLANE = 0xC000u/TEXT_PLANE = 0xC002u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_clear_row((uint16_t)in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x0240FCu, call, "sor2_story_clear_row", 0u)
