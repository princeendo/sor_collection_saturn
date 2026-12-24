/* Batch 69: the modes of the opening, the title, the select screen and the two endings. */
#include "sor1_game.h"

SOR1_COLD_CODE

enum { MODE = 0xFFFF00, PRESSED = 0xFFFC05, SCENE_TIME = 0xFFFA10, STEP = 0xFFF904, CREDITS_STEP = 0xFFF910 };

static bool start_pressed(void) { return (sor1_r8(PRESSED) & 0x80u) != 0u; }
static void next_mode(void) { sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u)); }
static void next_step(void) { sor1_w16(STEP, (uint16_t)(sor1_r16(STEP) + 2u)); }
/* The screen off for a build, and on again: the VDP's mode register from $FFFF48 and $FFFF46. */
static void screen_off(void) { sor1_dev_write(0xC00004u, sor1_r16(0xFFFF48u), 2u); }
static void screen_on(void) { sor1_dev_write(0xC00004u, sor1_r16(0xFFFF46u), 2u); }

static void clear(uint32_t blocks) {
    for (uint32_t at = 0xFF0000u, i = 0u; i < blocks; i++) at = sor1_fill128(at, 0u);
}

/* @inside $0090AA: the demo: mode $14, its buttons from $FF7000 and $FF8000. */
static void demo_start(void) {
    sor1_w16(MODE, 0x0014u);
    sor1_w8(0xFFFF2Au, 1u);
    sor1_w32(0xFFFF2Cu, 0x00FF7000u);
    sor1_w32(0xFFFF30u, 0x00FF8000u);
}

/* @routine $009214
 * The good ending: a step of its script and of the objects. Start, once $FFFA30 is $12 and the wait
 * $FFFB06 is $3E8 or less, goes to mode $C. */
void sor1_ending_mode(void) {
    if ((int8_t)sor1_r8(0xFFFA30u) >= 0x12 && (int16_t)sor1_r16(0xFFFB06u) <= 0x3E8 && start_pressed()) {
        sor1_objects_clear();
        sor1_w16(MODE, 0x000Cu);
        return;
    }
    sor1_script_step();
    sor1_objects_frame_all();
}

/* @routine $0091D4
 * Build the good ending's screen, then its first frame. */
void sor1_ending_mode_start(void) {
    screen_off();
    clear(507u);
    sor1_w16(0xFFFF06u, 2u);
    sor1_ending_load();
    sor1_sound_queue(0x91u);
    screen_on();
    next_mode();
    sor1_ending_mode();
}

/* @routine $00904E
 * The opening: a step of its script and of the objects; the script's end at mode 0 starts the demo.
 * Start goes to mode $10, before $FFFA30 is $16 to mode 8 with a player of type $7F. */
void sor1_opening_mode(void) {
    if (start_pressed()) {
        sor1_sound_queue(0xE1u);
        if ((int8_t)sor1_r8(0xFFFA30u) >= 0x16) {
            sor1_w16(MODE, 0x0010u);
            return;
        }
        sor1_objects_clear();
        sor1_w8(0xFFB800u, 0x7Fu);
        sor1_w16(MODE, 0x0008u);
        return;
    }
    sor1_script_step();
    const uint16_t mode = sor1_r16(MODE);
    if (mode == 0u) {
        demo_start();
        return;
    }
    if (mode != 6u) sor1_sound_queue(0xE1u);
    sor1_objects_frame_all();
}

/* @routine $008FD0
 * Clear the scores and the game's counts, build the opening, then its first frame. */
void sor1_opening_mode_start(void) {
    screen_off();
    for (uint32_t i = 0u; i < 10u; i++) sor1_w8(0xFFFF4Au + i * 12u, sor1_r8(0xFFFF4Au + i * 12u) & 0x3Fu);
    sor1_w16(0xFFFF02u, 0u);
    sor1_w16(0xFFFF04u, 0u);
    for (uint32_t at = 0xFFFF08u; at < 0xFFFF18u; at += 4u) sor1_w32(at, 0u);
    sor1_w8(0xFFFF2Au, 0u);
    sor1_w8(0xFFFF22u, 0u);
    sor1_w8(0xFFFF25u, 0u);
    sor1_w8(0xFFFF34u, 0u);
    sor1_w8(0xFFFF26u, 0u);
    sor1_w8(0xFFFF27u, 0u);
    sor1_w8(0xFFFF36u, 0u);
    sor1_w16(0xFFFF38u, 0u);
    sor1_sound_queue(0x83u);
    sor1_frame_wait();
    sor1_opening_load();
    sor1_w16(0xFFFF06u, 2u);
    screen_on();
    next_mode();
    sor1_opening_mode();
}

/* @routine $0090C8
 * The opening's end: once +$58 of the first player's object is set, the title is built, with 300
 * frames ($FFFA10) to wait. */
void sor1_opening_mode_end(void) {
    if (sor1_r8(0xFFB858u) != 0u) {
        sor1_object_clear_12b02(0xFFB800u);
        screen_off();
        sor1_title_build();
        screen_on();
        sor1_w16(SCENE_TIME, 0x012Cu);
        next_mode();
    }
    sor1_objects_frame_all();
}

/* @routine $009102
 * The built title: start goes to mode $10, the end of the wait starts the demo. */
void sor1_title_mode(void) {
    sor1_w8(0xFFFA0Eu, 0u);
    if (start_pressed()) {
        sor1_objects_clear();
        sor1_w16(MODE, 0x0010u);
        return;
    }
    const uint16_t left = (uint16_t)(sor1_r16(SCENE_TIME) - 1u);
    sor1_w16(SCENE_TIME, left);
    if (left == 0u) {
        sor1_objects_clear();
        demo_start();
        return;
    }
    sor1_objects_frame_all();
}

/* @routine $009278
 * The bad ending, with its credits: the step $FFF910 of the table at $0088A0, then the objects. */
void sor1_credits_mode(void) {
    switch (sor1_r16(CREDITS_STEP)) {
    case 0x00u: sor1_fade_in_next(); break;
    case 0x02u: sor1_letter_start_first(); break;
    case 0x04u: sor1_letter_fade_first(); break;
    case 0x06u: sor1_letter_start(0x0089A8u); break;
    case 0x08u: sor1_letter_fade(0x0089A8u); break;
    case 0x0Au: case 0x20u: sor1_letters_wait_start(); break;
    case 0x0Cu: case 0x22u: sor1_letters_wait(); break;
    case 0x0Eu: sor1_letters_again(); break;
    case 0x10u: sor1_letter_white_first(); break;
    case 0x12u: sor1_letter_fade_out_first(); break;
    case 0x14u: sor1_letter_white_second(); break;
    case 0x16u: sor1_letter_fade_out(); break;
    case 0x18u: sor1_credits_start(); break;
    case 0x1Au: sor1_credits_roll(); break;
    case 0x1Cu: sor1_ending_b930(); break;
    case 0x1Eu: sor1_ending_hold(); break;
    case 0x24u: sor1_ending_fade_start(); break;
    case 0x26u: sor1_ending_fade(); break;
    case 0x28u: sor1_letter_start_last(); break;
    case 0x2Au: sor1_letter_fade_last(); break;
    case 0x2Cu: sor1_ending_start_wait_first(); break;
    case 0x2Eu: sor1_ending_start_wait(); break;
    case 0x30u: sor1_ending_fade_out(); break;
    default: sor1_outside_slice(0x008898u); break;
    }
    sor1_objects_frame();
}

/* @routine $009250
 * Build the bad ending's screen, then its first frame. */
void sor1_credits_mode_start(void) {
    screen_off();
    sor1_vdp_clear();
    sor1_credits_load();
    sor1_pads_ignore();
    screen_on();
    next_mode();
    sor1_credits_mode();
}

/* @routine $0092A8
 * The select screen, a step ($FFF904) a frame: the fade in, the choice until every player has
 * chosen ($FFF908), 18 frames, the fade out, then the game's counts and mode $28. */
void sor1_select_mode(void) {
    switch (sor1_r16(STEP)) {
    case 0u:
        sor1_sound_queue(0x8Au);
        next_step();
        sor1_objects_frame();
        break;
    case 2u:
        if (sor1_fade_in_all() != 0u) break;
        next_step();
        sor1_w8(0xFFB95Cu, 1u);
        if (sor1_r8(0xFFFF18u) == 3u) sor1_w8(0xFFBA5Cu, 1u);
        break;
    case 4u:
        sor1_select_blink();
        sor1_objects_frame();
        if (sor1_r16(0xFFF908u) != (sor1_r8(0xFFFF18u) == 1u ? 1u : 2u)) break;
        next_step();
        sor1_w16(0xFFFB0Cu, 0x0040u);
        sor1_w16(0xFFF90Au, 0x0012u);
        break;
    case 6u: {
        const uint16_t left = (uint16_t)(sor1_r16(0xFFF90Au) - 1u);
        sor1_w16(0xFFF90Au, left);
        if (left == 0u) next_step();
        break;
    }
    case 8u:
        if (sor1_fade_out() == 0u) next_step();
        break;
    case 0xAu: {
        const uint8_t lives = (uint8_t)(sor1_r16(0xFFFFCAu) * 2u + 1u);
        sor1_w16(0xFFFF1Au, 3u);
        sor1_w16(0xFFFF1Cu, 3u);
        sor1_w8(0xFFFF20u, lives);
        sor1_w8(0xFFFF23u, lives);
        sor1_w8(0xFFFF22u, 0u);
        sor1_w8(0xFFFF25u, 0u);
        sor1_w8(0xFFFF21u, 0u);
        sor1_w8(0xFFFF24u, 0u);
        sor1_w16(MODE, 0x0028u);
        sor1_sound_queue(0xE1u);
        break;
    }
    default: sor1_outside_slice(0x001716u); break;
    }
}
