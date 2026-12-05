/*
 * $02391E sor2_story_text_frame: no register inputs; its caller reads
 * none. Work RAM, the port writes (the font's DMA) and the device reads
 * (the version and the Z80 bus grant), in order, are compared. The intro
 * runs before Stage 1 (route ticks 300 on); step 0 is the first capture,
 * step 2 starts near the 330th. The version reads answer an export
 * console (@export-console): the Japanese set-up unpacks a kanji font no
 * pack holds, and the Japanese text goes through the kanji writer
 * $0242BE, both outside the slice. Sweeps: $FF9014 one frame short of
 * step 2's wait, a line's end ($FF9036 negative), and a fade out
 * ($FF9106) that step 0 clears (the intro's start has cleared it).
 *
 * @from 300
 * @every 1
 * @device-reads
 * @export-console
 * @sweep FF9014 0 0 --set8 FF9014 00 --set8 FF9015 3A --max 512
 * @sweep FF9036 0 0 --set8 FF9036 FF --set8 FF9037 FF --max 512
 * @sweep FF9106 0 0 --set8 FF9107 05
 * @mutant s/    case 0u:/    case 5u:/
 * @mutant s/    sor2_w16(TEXT_FRAMES, (uint16_t)(sor2_r16(TEXT_FRAMES) + 1u));//
 * @mutant s/        sor2_w16(TEXT_FRAMES, 0u);//
 * @mutant s/sor2_w8(TEXT_CHAR_SIZE, 1u);/sor2_w8(TEXT_CHAR_SIZE, 2u);/
 * @mutant s/EXPORT_TILE_BASE = 0x0760u/EXPORT_TILE_BASE = 0x0700u/
 * @mutant s/EXPORT_TEXT = 0x02496Eu/EXPORT_TEXT = 0x024682u/
 * @mutant s/FIRST_ROW_EXPORT = 0x18u/FIRST_ROW_EXPORT = 0x15u/
 * @mutant s/if (sor2_r16(TEXT_LINE_NO) == 1u) {/if (sor2_r16(TEXT_LINE_NO) == 2u) {/
 * @mutant s/TEXT_WAIT = 0x3Cu/TEXT_WAIT = 0x3Bu/
 * @mutant s/3u + 4u))/3u + 5u))/
 * @mutant s/if ((int16_t)sor2_r16(TEXT_CHAR) < 0) sor2_w16(TEXT_CHAR, 0u);//
 * @mutant s/        sor2_w16(FADE_OUT_FRAMES, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_text_frame();
    return true;
}

SOR2_PARITY_ENTRY(0x02391Eu, call, "sor2_story_text_frame", 0u)
