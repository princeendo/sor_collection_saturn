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
 * The route leaves the intro in step 2, so the later sweeps set the step
 * $FF9012, its frame count $FF9014 (one less than the frame wanted: the
 * routine counts it first), the line $FF9010 and, for the lines written,
 * the export line table ($FF9040, one byte a character): step 2's page
 * (frames $396, $397, $3A2 and one between), step 3 (before frame $3C;
 * typing line 4 and a line's end; with $FF9045 set; frames $24C, $24D,
 * $258) and step 4 (before and at frame $78; each scroll layer
 * $FF9004/8/C a row's height on, with line 0 and the third layer's
 * first line 6 at its limit; the end frame; the last line $1B).
 *
 * @from 300
 * @every 1
 * @device-reads
 * @export-console
 * @sweep FF9014 0 0 --set8 FF9014 00 --set8 FF9015 3A --max 512
 * @sweep FF9036 0 0 --set8 FF9036 FF --set8 FF9037 FF --max 512
 * @sweep FF9106 0 0 --set8 FF9107 05
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 02 --set8 FF9010 00 --set8 FF9011 04 --set8 FF9014 03 --set8 FF9015 95
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 02 --set8 FF9010 00 --set8 FF9011 04 --set8 FF9014 03 --set8 FF9015 96 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 02 --set8 FF9010 00 --set8 FF9011 04 --set8 FF9014 03 --set8 FF9015 A1
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 02 --set8 FF9010 00 --set8 FF9011 04 --set8 FF9014 03 --set8 FF9015 9F
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 03 --set8 FF9014 00 --set8 FF9015 10 --set8 FF9045 00
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 03 --set8 FF9010 00 --set8 FF9011 04 --set8 FF9036 00 --set8 FF9037 00 --set8 FF9014 00 --set8 FF9015 40 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 03 --set8 FF9010 00 --set8 FF9011 05 --set8 FF9036 FF --set8 FF9037 FF --set8 FF9014 00 --set8 FF9015 40 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 03 --set8 FF9010 00 --set8 FF9011 06 --set8 FF9045 01 --set8 FF9014 01 --set8 FF9015 00
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 03 --set8 FF9010 00 --set8 FF9011 06 --set8 FF9045 00 --set8 FF9014 02 --set8 FF9015 4B
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 03 --set8 FF9010 00 --set8 FF9011 06 --set8 FF9045 00 --set8 FF9014 02 --set8 FF9015 4C --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 03 --set8 FF9010 00 --set8 FF9011 06 --set8 FF9045 00 --set8 FF9014 02 --set8 FF9015 57
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 00 --set8 FF9015 6F
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 00 --set8 FF9015 77
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 01 --set8 FF9015 00 --set8 FF9010 00 --set8 FF9011 05 --set8 FF9004 00 --set8 FF9005 10 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 01 --set8 FF9015 00 --set8 FF9010 00 --set8 FF9011 05 --set8 FF9004 00 --set8 FF9005 00 --set8 FF9008 00 --set8 FF9009 10 --set8 FF9032 C0 --set8 FF9033 00 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 01 --set8 FF9015 00 --set8 FF9010 00 --set8 FF9011 00 --set8 FF9004 00 --set8 FF9005 00 --set8 FF9008 00 --set8 FF9009 10 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 01 --set8 FF9015 00 --set8 FF9010 00 --set8 FF9011 0B --set8 FF9004 00 --set8 FF9005 00 --set8 FF9008 00 --set8 FF9009 00 --set8 FF900C 00 --set8 FF900D 10 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 01 --set8 FF9015 00 --set8 FF9010 00 --set8 FF9011 0A --set8 FF9004 00 --set8 FF9005 00 --set8 FF9008 00 --set8 FF9009 00 --set8 FF900C 00 --set8 FF900D 10 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 06 --set8 FF9015 C0 --set8 FF9010 00 --set8 FF9011 05 --set8 FF9004 00 --set8 FF9005 10 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
 * @sweep FF9012 0 0 --set8 FF9012 00 --set8 FF9013 04 --set8 FF9014 01 --set8 FF9015 00 --set8 FF9010 00 --set8 FF9011 1B --set8 FF9004 00 --set8 FF9005 10 --set8 FF9040 00 --set8 FF9041 02 --set8 FF9042 49 --set8 FF9043 6E --set8 FF9044 01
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
 * @mutant s/STEP2_FADE_FRAME = 0x0396u/STEP2_FADE_FRAME = 0x0395u/
 * @mutant s/text_page_redraw(3u, 1u, TEXT_END_LINE)/text_page_redraw(2u, 1u, TEXT_END_LINE)/
 * @mutant s/(line - first) \* 3u + 4u), line)/(line - first) * 3u + 5u), line)/
 * @mutant s/LINES_FADE_FRAMES = 0x0Bu/LINES_FADE_FRAMES = 0x0Cu/
 * @mutant s/PALETTE_LINE2 = 0xFFFFEC42u/PALETTE_LINE2 = 0xFFFFEC62u/
 * @mutant s/    sor2_clear_plane_a();//
 * @mutant s/if ((done \& 0x01u) != 0u) {/if ((done \& 0x02u) != 0u) {/
 * @mutant s/(uint8_t)(done \& ~0x01u)/done/
 * @mutant s/TEXT_LINE_NO) - 4u) \* 3u + 4u)/TEXT_LINE_NO) - 3u) * 3u + 4u)/
 * @mutant s/STEP3_REDRAW_FRAME = 0x024Du/STEP3_REDRAW_FRAME = 0x024Eu/
 * @mutant s/STEP4_WAIT = 0x78u/STEP4_WAIT = 0x79u/
 * @mutant s/k_roll_export = {0x10u,/k_roll_export = {0x11u,/
 * @mutant s/0x06C2u, 0x1Bu/0x06C1u, 0x1Bu/
 * @mutant s/0x1Bu, 0x0Du, 5u, 0x0Eu}/0x1Bu, 0x0Du, 4u, 0x0Eu}/
 * @mutant s/sor2_story_put_line(0x17u, line)/sor2_story_put_line(0x18u, line)/
 * @mutant s/        if (line == 0u) return;//
 * @mutant s/if ((int16_t)line < 6) return;/if ((int16_t)line < 7) return;/
 * @mutant s/        sor2_w16(STORY_COUNT, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_text_frame();
    return true;
}

SOR2_PARITY_ENTRY(0x02391Eu, call, "sor2_story_text_frame", 0u)
