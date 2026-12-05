/*
 * $023F70 sor2_story_type_text: the text row in D0.W; its callers read
 * no register. Work RAM, the port writes and the version reads, in
 * order, are compared. The intro runs before Stage 1 (route ticks 300
 * on). The version reads answer an export console (@export-console):
 * the Japanese path draws through the kanji writer $0242BE, outside the
 * slice, so it is not checked. The sweep: past a line's end ($FF9036
 * negative).
 *
 * @from 300
 * @every 1
 * @device-reads
 * @export-console
 * @sweep FF9036 0 0 --set8 FF9036 FF --set8 FF9037 FF
 * @mutant s/bool step = index == 0u;/bool step = false;/
 * @mutant s/step = t == 0u;/step = t == 1u;/
 * @mutant s/if ((int16_t)index >= 0) {/if ((int16_t)index > 0) {/
 * @mutant s/if ((int16_t)index >= 0) {/if (1) {/
 * @mutant s/EXPORT_FRAMES = 7u/EXPORT_FRAMES = 6u/
 * @mutant s/EXPORT_FADE = 6u/EXPORT_FADE = 5u/
 * @mutant s/if (sor2_r16(FADE_IN_FRAMES) == 1u) {/if (sor2_r16(FADE_IN_FRAMES) == 2u) {/
 * @mutant s/if (sor2_r16(FADE_IN_FRAMES) == 0u) sor2_story_palette();//
 * @mutant s/TILES_SET = 0xE000u/TILES_SET = 0xC000u/
 * @mutant s/(sor2_r8(TEXT_COLUMN) - sor2_r8(TEXT_CHAR_SIZE))/(sor2_r8(TEXT_COLUMN) - 2u)/
 * @mutant s/sor2_w16(TEXT_CHAR, (uint16_t)(sor2_r16(TEXT_CHAR) - 1u));//
 * @mutant s/sor2_w16(STORY_COUNT, STORY_COLOUR_COUNT);//
 * @mutant s/sor2_w16(FADE_IN_LEVEL, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_type_text((uint16_t)in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x023F70u, call, "sor2_story_type_text", 0u)
