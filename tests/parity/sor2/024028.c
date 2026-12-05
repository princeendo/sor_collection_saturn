/*
 * $024028 sor2_story_put_next_char: the text row in D0.W; its callers
 * read no register. Work RAM, the port writes and the version reads, in
 * order, are compared. The intro runs before Stage 1 (route ticks 300
 * on). The version reads answer an export console (@export-console):
 * the Japanese path draws through the kanji writer $0242BE, outside the
 * slice, so it is not checked.
 *
 * @from 300
 * @every 1
 * @device-reads
 * @export-console
 * @mutant s/if (index == 0u) {/if (index == 1u) {/
 * @mutant s/TEXT_PLANE = 0xC000u/TEXT_PLANE = 0xC080u/
 * @mutant s/2u \* sor2_r8(TEXT_COLUMN)/sor2_r8(TEXT_COLUMN)/
 * @mutant s/PLANE_ROW = 0x80u/PLANE_ROW = 0x40u/
 * @mutant s/sor2_w16(TEXT_CHAR, 0xFFFFu);/sor2_w16(TEXT_CHAR, 0u);/
 * @mutant s/(index \* sor2_r8(TEXT_CHAR_SIZE))/(index * 2u)/
 * @mutant s/(sor2_r16(TEXT_LINE_NO) \* 2u)/(sor2_r16(TEXT_LINE_NO) * 4u)/
 * @mutant s/if (c == 0u) goto line_end;/if (c == 0u) return;/
 * @mutant s/(sor2_r8(TEXT_COLUMN) + sor2_r8(TEXT_CHAR_SIZE))/(sor2_r8(TEXT_COLUMN) + 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_put_next_char((uint16_t)in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x024028u, call, "sor2_story_put_next_char", 0u)
