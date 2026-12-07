/*
 * $0240B8 sor2_story_put_line: the text row in D0.W, the line in D1.W.
 * Its callers read no register it leaves. Work RAM, the port writes and
 * the version reads, in order, are compared. The version reads answer
 * an export console (@export-console): the Japanese path ($024282) is
 * outside the slice and not checked.
 *
 * @from 140840
 * @every 1
 * @device-reads
 * @export-console
 * @mutant s/TEXT_PLANE + 2u \* indent/TEXT_PLANE + indent/
 * @mutant s/PLANE_ROW = 0x80u/PLANE_ROW = 0x40u/
 * @mutant s/(uint16_t)(line \* 2u)/(uint16_t)(line * 4u)/
 * @mutant s/sor2_w8(TEXT_ROW, (uint8_t)text_row);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_put_line((uint16_t)in->d[0], (uint16_t)in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x0240B8u, call, "sor2_story_put_line", 0u)
