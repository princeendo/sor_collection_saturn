/* Batch 19, the entries no route runs while a stage loads or plays: the bad ending's
 * credits and last steps, and the options screen. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };
enum { STEP = 0xFFF910, WAIT = 0xFFF91C, FADE_STEP = 0xFFF91E, TEXT = 0xFFF922, LINE = 0xFFF926 };
enum { SCROLL = 0xFFE00E, OPTION = 0xFFFB0E };

static void next_step(void) { sor1_w16(STEP, (uint16_t)(sor1_r16(STEP) + 2u)); }

/* @routine $008A62
 * The rolling credits: half a line up a frame ($FFE00E, a long). At every sixteenth line
 * the VBlank handler's line at $FFF926 gets the VRAM command of the plane row that comes
 * in, and 40 cells: the text at $FFF922 if its first byte is this place over 16, else
 * blanks. $FE ends a line; $FF ends the text: next step, the last cell blank, and no
 * roll. */
void sor1_credits_roll(void) {
    const uint16_t at = sor1_r16(SCROLL);
    if ((at & 0x0Fu) == 0u && sor1_r16(SCROLL + 2u) == 0u) {
        uint32_t text = sor1_r32(TEXT), to = LINE;
        const bool here = at == (uint32_t)sor1_data(text++, 1u)[0] << 4;
        sor1_w16(to, (uint16_t)(0x4004u | ((at + 0xF0u) & 0xF0u) << 4));
        to += 2u;
        int32_t left = 40;
        while (here) {
            const uint8_t letter = sor1_data(text++, 1u)[0];
            if (letter == 0xFFu) {
                next_step();
                sor1_w16(to - 2u, 0u);
                return;
            }
            if (letter == 0xFEu) {
                sor1_w32(TEXT, text);
                break;
            }
            sor1_w16(to, (uint16_t)(0x87C0u + letter));
            to += 2u;
            left--;
        }
        for (; left > 0; left--, to += 2u) sor1_w16(to, 0u);
    }
    sor1_w32(SCROLL, sor1_r32(SCROLL) + 0x8000u);
}

/* @routine $008D74
 * A step that does nothing. */
void sor1_ending_hold(void) { }

/* @routine $008D76
 * Set the fade's count, 4 frames now and 4 for each later level; next step. */
void sor1_ending_fade_start(void) {
    sor1_w16(WAIT, 0x0404u);
    next_step();
}

/* @routine $008D82
 * Every $FFF91D frames, the next of five palettes, two lists of the table at $01F716
 * each time: the one all share, and the one of picture $FFF90C. After the last, colour
 * 1 is white and the next step comes. */
void sor1_ending_fade(void) {
    const uint8_t left = (uint8_t)(sor1_r8(WAIT) - 1u);
    sor1_w8(WAIT, left);
    if (left != 0u) return;
    const uint16_t level = (uint16_t)(sor1_r16(FADE_STEP) + 2u);
    sor1_w16(FADE_STEP, level);
    if (level >= 12u) {
        next_step();
        sor1_w16(0xFFF402u, 0x0EEEu);
        return;
    }
    sor1_w8(WAIT, sor1_r8(WAIT + 1u));
    const uint32_t table = 0x01F716u, shared = table + level - 2u;
    const uint32_t own = shared + (sor1_r16(0xFFF90Cu) + 1u) * 10u;
    sor1_palette_load(table + sor1_be16(sor1_data(shared, 2u)));
    sor1_palette_load(table + sor1_be16(sor1_data(own, 2u)));
}

/* @routine $008DF6
 * Wait for Start on the pad of the player that $FFF90E names, then set a fade of $40
 * steps and ask for sound $E0; next step. */
void sor1_ending_start_wait(void) {
    if ((sor1_r8(sor1_r8(0xFFF90Eu) != 0u ? 0xFFFC09u : 0xFFFC05u) & 0x80u) == 0u) return;
    next_step();
    sor1_w16(0xFFFB0Cu, 0x40u);
    sor1_sound_queue(0xE0u);
}

/* @routine $008E1E
 * Fade to black, then game mode 0. */
void sor1_ending_fade_out(void) {
    if (sor1_fade_out() == 0u) sor1_w16(0xFFFF00u, 0u);
}

/* @routine $0011D4
 * The options screen's first value: 11 cells of entry $FFFFC4 of the table at $01C684,
 * `add` set in each. The original enters here with 0, and at $0011D6 with its own D4. */
void sor1_options_name(uint16_t add) {
    const uint8_t *name = sor1_data(0x01C684u + (uint32_t)((int16_t)sor1_r16(0xFFFFC4u) * 12), 11u);
    sor1_dev_write(VDP_CTRL, 0x43A40003u, 4u);
    for (uint32_t i = 0; i < 11u; i++) sor1_dev_write(VDP_DATA, name[i] | add, 2u);
}

/* @routine $007F30
 * Clear VRAM $D000-$DFFF. */
void sor1_vram_d000_clear(void) {
    sor1_dev_write(VDP_CTRL, 0x50000003u, 4u);
    for (uint32_t i = 0; i < 32u; i++) sor1_vdp_fill(0u);
}

/* @routine $0014F2
 * Up or down on the options screen: the next line's step in $FFFB0E, round from $24 to
 * $10, and sound $B9. Unless $FFFA7B is set, $1C to $22 are stepped over. The callers
 * leave their line when it returns true (Z clear). As in the original, that is also
 * false after a move if $B9 is in the queue already. */
bool sor1_options_move(void) {
    const uint8_t pressed = sor1_r8(0xFFFC05u) & 3u;
    if (pressed == 0u) return false;
    const bool all = sor1_r8(0xFFFA7Bu) != 0u;
    uint16_t line = sor1_r16(OPTION);
    if ((pressed & 1u) == 0u) {
        line = (uint16_t)(line + 2u);
        if (!all && (line & 0xFFu) == 0x1Cu) line = 0x24u;
        if ((line & 0xFFu) >= 0x26u) line = 0x10u;
    } else {
        line = (uint16_t)(line - 6u);
        if (!all && (line & 0xFFu) == 0x20u) line = 0x18u;
        if ((line & 0xFFu) < 0x10u) line = 0x24u;
    }
    sor1_w16(OPTION, line);
    bool waiting = false;
    for (uint32_t i = 0; i < 3u; i++) waiting = waiting || sor1_r8(0xFFF00Au + i) == 0xB9u;
    sor1_sound_queue(0xB9u);
    return !waiting;
}

static void digit_send(uint32_t command, uint16_t digit, uint16_t add) {
    sor1_dev_write(VDP_CTRL, command, 4u);
    sor1_dev_write(VDP_DATA, (uint16_t)(digit + 0x1Cu + add), 2u);
}

/* @routine $0013E6
 * The options screen's lives digit, from the option at $FFFFCA; `add` (D4) is the
 * palette of a chosen or another line. Shown only when $FFFA7B is set. */
void sor1_options_lives(uint16_t add) { digit_send(0x4AA40003u, (uint16_t)(sor1_r16(0xFFFFCAu) * 2u), add); }

/* @routine $00145A
 * The same for the stage number at $FFFF02. */
void sor1_options_stage(uint16_t add) { digit_send(0x4BA40003u, sor1_r16(0xFFFF02u), add); }
