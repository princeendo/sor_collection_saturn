/* Batch 67: the main menu and the options screen. */
#include "sor1_game.h"

SOR1_COLD_CODE

enum { STEP = 0xFFFB0E, PRESSED = 0xFFFC05, ALL_OPTIONS = 0xFFFA7B, MODE = 0xFFFF00 };

static void next_step(void) { sor1_w16(STEP, (uint16_t)(sor1_r16(STEP) + 2u)); }

/* An options line reached: its byte maps, and its value in the chosen palette. */
static void line_reached(uint32_t maps, void (*show)(uint16_t)) {
    next_step();
    sor1_byte_maps(maps);
    show(0u);
}

/* On an options line: up or down leaves it (the value in the other palette); right and left step
 * its value at `at` through 0 to `last`, round at the ends. True: left, or stepped. */
static bool line_step(uint32_t at, uint16_t last, uint32_t maps, void (*show)(uint16_t)) {
    if (sor1_options_move()) {
        sor1_byte_maps(maps);
        show(0x2000u);
        return true;
    }
    const uint8_t pressed = sor1_r8(PRESSED) & 0x0Cu;
    if (pressed == 0u) return false;
    uint16_t value = sor1_r16(at);
    if ((pressed & 8u) != 0u) {
        value = value >= last ? 0u : (uint16_t)(value + 1u);
    } else {
        value = (int16_t)(value - 1u) < 0 ? last : (uint16_t)(value - 1u);
    }
    sor1_w16(at, value);
    show(0u);
    return true;
}

/* @inside $00114A: the menu's choice (+$40 of $FFB800): 0 or 1 starts a game for one or two players
 * ($FFFF18, mode $20); 2 goes on to the options, all of them ($FFFA7B) with the other pad's
 * buttons $FFFC08 at exactly $78. */
static void menu_chosen(void) {
    const uint16_t choice = sor1_r16(0xFFB840u);
    if (choice < 2u) {
        sor1_w8(0xFFFF18u, sor1_data(0x00117Au + choice, 1u)[0]);
        sor1_w16(MODE, 0x0020u);
        return;
    }
    if (sor1_r8(0xFFFC08u) == 0x78u) sor1_w8(ALL_OPTIONS, 1u);
    next_step();
}

/* @inside $00117C: the options screen, its first line shown as chosen. */
static void options_build(void) {
    sor1_vram_planes_clear();
    sor1_w32(0xFFDA00u, 0u);
    sor1_byte_maps(0x0D0C0504u);
    sor1_byte_maps(0x10u);
    sor1_options_name(0u);
    sor1_options_level(0x2000u);
    sor1_options_buttons(0x2000u);
    if (sor1_r8(ALL_OPTIONS) != 0u) {
        sor1_options_lives(0x2000u);
        sor1_options_stage(0x2000u);
        sor1_byte_maps(0x0F0Eu);
    }
    next_step();
}

/* @routine $00108E
 * The main menu and the options screen, a step ($FFFB0E) a frame: the fade in, the menu, the fade
 * out, the choice, then the options' lines. Start on the options screen goes to the last fade out
 * ($28), after which the mode is $10. */
void sor1_menu_step(void) {
    if (sor1_r16(STEP) >= 0x10u && sor1_r16(STEP) < 0x28u && (sor1_r8(PRESSED) & 0x80u) != 0u) {
        sor1_sound_queue(0xE1u);
        sor1_w16(STEP, 0x28u);
    }
    switch (sor1_r16(STEP)) {
    case 0x00u:
        sor1_menu_cursor();
        if (sor1_fade_in_all() == 0u) next_step();
        break;
    case 0x02u:
        if ((sor1_r8(PRESSED) & 0xF0u) == 0u) {
            sor1_title_choice();
            sor1_menu_cursor();
            break;
        }
        sor1_sound_queue(0xBAu);
        next_step();
        break;
    case 0x04u:
    case 0x28u:
        sor1_w16(0xFFFB0Cu, 0x40u);
        next_step();
        break;
    case 0x06u:
    case 0x2Au:
        if (sor1_fade_out() == 0u) next_step();
        break;
    case 0x08u: menu_chosen(); break;
    case 0x0Au: options_build(); break;
    case 0x0Cu:
        sor1_palette_full(0x072684u);
        sor1_w16(0xFFFB0Cu, 0x40u);
        next_step();
        break;
    case 0x0Eu:
        if (sor1_fade_in_all() == 0u) next_step();
        break;
    case 0x10u: line_reached(5u, sor1_options_name); break;
    case 0x12u: { /* the sounds: the other buttons play the chosen one */
        const uint8_t pressed = sor1_r8(PRESSED);
        if (line_step(0xFFFFC4u, 0x48u, 0x0Bu, sor1_options_name)) {
            sor1_sound_queue(0xE1u);
        } else if ((pressed & 0xF0u) != 0u) {
            sor1_sound_queue(sor1_data(0x00128Au + sor1_r16(0xFFFFC4u), 1u)[0]);
        }
        break;
    }
    case 0x14u: line_reached(6u, sor1_options_level); break;
    case 0x16u: (void)line_step(0xFFFFC6u, 3u, 0x0Cu, sor1_options_level); break;
    case 0x18u: line_reached(7u, sor1_options_buttons); break;
    case 0x1Au: (void)line_step(0xFFFFC8u, 2u, 0x0Du, sor1_options_buttons); break;
    case 0x1Cu: line_reached(8u, sor1_options_lives); break;
    case 0x1Eu: (void)line_step(0xFFFFCAu, 3u, 0x0Eu, sor1_options_lives); break;
    case 0x20u: line_reached(9u, sor1_options_stage); break;
    case 0x22u: (void)line_step(0xFFFF02u, 7u, 0x0Fu, sor1_options_stage); break;
    case 0x24u:
        next_step();
        sor1_byte_maps(0x0Au);
        break;
    case 0x26u:
        if (sor1_options_move()) {
            sor1_byte_maps(0x10u);
        } else if ((sor1_r8(PRESSED) & 0xF0u) != 0u) {
            next_step();
        }
        break;
    case 0x2Cu: sor1_w16(MODE, 0x0010u); break;
    default: sor1_outside_slice(0x0010C0u); break;
    }
}
