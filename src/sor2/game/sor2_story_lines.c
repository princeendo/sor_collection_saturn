/*
 * The story screens' whole lines (M2.2c): a line of the text table
 * written at once, and a row blanked. On a Japanese console both go
 * through code outside the slice ($024282, $0244C0); parity answers the
 * version reads as an export console.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    IO_VERSION = 0xA10001u,     /* bit 7: an export console */
    EXPORT = 0x80u,
    TEXT_TABLE = 0xFFFF9040u,   /* long: words, each an offset from itself to a line */
    TEXT_ROW = 0xFFFF9035u,     /* byte: the row being written */
    TEXT_PLANE = 0xC000u,       /* plane A in VRAM */
    PLANE_ROW = 0x80u,
    BLANK_LINE = 0x024158u,     /* 40 spaces */
};

static bool export_console(void) { return (sor2_dev_read(IO_VERSION, 1u) & EXPORT) != 0u; }

/*
 * @routine $0240B8
 *
 * Write line `line` (D1.W) of the text table at $FF9040 whole on the
 * text row `row` (D0.W; $024016 wraps it below the first line, and
 * $FF9035 takes it): at plane A $C000 + row * $80 + 2 * its indent
 * ($02422A), through $0242A0 on an export console, else through $024282
 * (outside the slice). Its callers ($023BE4, $023CEE and others) return
 * at once and read no register it leaves.
 */
void sor2_story_put_line(uint16_t row, uint16_t line) {
    const uint16_t text_row = sor2_story_text_row(row);
    sor2_w8(TEXT_ROW, (uint8_t)text_row);
    uint32_t str = sor2_r32(TEXT_TABLE) + (uint32_t)(int32_t)(int16_t)(uint16_t)(line * 2u);
    str += (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(str, 2u));
    const uint16_t indent = sor2_story_text_indent(str);
    const uint16_t vram = (uint16_t)(TEXT_PLANE + 2u * indent + (uint16_t)(text_row * PLANE_ROW));
    if (export_console()) {
        sor2_story_put_string(str, vram);
    } else {
        sor2_outside_slice(0x024282u);
    }
}

/*
 * @routine $0240FC
 *
 * Blank the text row `row` (D0.W; $024016 wraps it below the first
 * line): on an export console the 40 spaces at $024158 written from
 * plane A $C000 + row * $80 ($0242A0). A Japanese console sets $FF9035
 * to the row - 3 and goes on through $0244C0 and $024282 (outside the
 * slice). Its callers ($023E34, $023EF4) return at once and read no
 * register it leaves.
 */
void sor2_story_clear_row(uint16_t row) {
    if (export_console()) {
        const uint16_t text_row = sor2_story_text_row(row);
        sor2_story_put_string(BLANK_LINE, (uint16_t)(TEXT_PLANE + (uint16_t)(text_row * PLANE_ROW)));
        return;
    }
    sor2_w8(TEXT_ROW, (uint8_t)(sor2_story_text_row(row) - 3u));
    sor2_outside_slice(0x0244C0u);
}
