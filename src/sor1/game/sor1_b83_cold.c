/* Batch 83: the count of the bonuses after a stage. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum {
    MODE = 0xFFFF00, STAGE = 0xFFFF02, STEP = 0xFFFB4C, PLAYING = 0xFFFF18, WAIT = 0xFFFB4E, CHANGED = 0xFFFA4F,
    LINE = 0xFF8000, TIME = 0xFFFB00, SCORE_1 = 0xFFFF08, SCORE_2 = 0xFFFF10, PLAYER_1 = 0xFFB800,
    PLAYER_2 = 0xFFB880, VDP_CTRL = 0xC00004,
    /* the ends of the bonuses' numbers, three decimal bytes each */
    BONUS_1 = 0xFFFC40, BONUS_2 = 0xFFFC44, BONUS_3 = 0xFFFC48, BONUS_4 = 0xFFFC4C, BONUS_5 = 0xFFFC50,
    /* the lines' texts */
    TEXT_1 = 0x018564, TEXT_2 = 0x018580, TEXT_3 = 0x01859C, TEXT_HEAD = 0x0185B8, TEXT_4 = 0x0185D4,
    TEXT_5 = 0x0185F0
};

static void next_step(void) { sor1_w16(STEP, (uint16_t)(sor1_r16(STEP) + 2u)); }
static bool is_playing(uint8_t bit) { return (sor1_r8(PLAYING) & bit) != 0u; }

/* Step 2 ($0183F0): the title in tall letters and the stage's number. */
static void title(void) {
    const uint8_t *text = sor1_data(0x018468u, 13u);
    sor1_w32(LINE, 0x438E0003u);
    sor1_w32(LINE + 4u, 0x00190001u);
    for (uint32_t i = 0u; i < 13u; i++) {
        const uint32_t to = LINE + 8u + i * 4u;
        if (text[i] == 0u) {
            sor1_w32(to, 0u);
            sor1_w32(to + 0x34u, 0u);
            continue;
        }
        const uint8_t *cells = sor1_data(0x06EE4Eu + text[i] * 4u, 4u);
        sor1_w16(to, 0x2100u | cells[0]);
        sor1_w16(to + 2u, 0x2100u | cells[2]);
        sor1_w16(to + 0x34u, 0x2100u | cells[1]);
        sor1_w16(to + 0x36u, 0x2100u | cells[3]);
    }
    const uint16_t number = (uint16_t)(sor1_r16(STAGE) * 2u + 0x26C2u);
    sor1_w16(LINE + 0x22u, number);
    sor1_w16(LINE + 0x56u, (uint16_t)(number + 1u));
    sor1_w8(CHANGED, 1u);
    next_step();
}

/* A line with its bonus, unless that is 0; or the line as it is counted, in other colours. */
static void bonus_line(uint32_t text, uint32_t end) { sor1_bonus_cells(sor1_line_queue(text, 0x2000u), end - 3u); }
static void bonus_line_lit(uint32_t text, uint32_t end) { sor1_bonus_digits(sor1_line_queue_2(text), end - 3u, 0x47DBu); }

/* Entry 1 of the scores' table to player 2's score, with its sound; sor1_bonus_one() is player 1's. */
static void score_2(void) {
    sor1_score_add_entry(SCORE_2 + 4u, 1u);
    sor1_bonus_sound();
}

/* A step of a bonus's count: entry 13 to the bonus. False when it is at 0, which ends it. */
static bool count_down(uint32_t end, uint8_t number) {
    if (sor1_r32(end - 4u) == 0u) {
        next_step();
        return false;
    }
    sor1_w8(0xFFFA50u, number);
    sor1_score_add_entry(end, 0x0Du);
    sor1_bonus_sound();
    return true;
}
static void count_both(uint32_t end, uint8_t number) {
    if (!count_down(end, number)) return;
    if (is_playing(1u)) sor1_bonus_one();
    if (is_playing(2u)) score_2();
}
static void count_one(uint32_t end, uint8_t number) {
    if (!count_down(end, number)) return;
    if (sor1_r16(STEP) < 0x46u) sor1_bonus_one();
    else score_2();
}

/* A player whose score goes among the best comes back as type $F. */
static bool player_among_best(uint32_t player, uint32_t score) {
    sor1_w8(player, 0u);
    if (!sor1_score_best(player, score)) return false;
    sor1_w8(player, 0x0Fu);
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) | 0x80u);
    sor1_w8(player + 0x30u, 0u);
    return true;
}

/* Step $46 ($0186B0). */
static void end_player_1(void) {
    sor1_w8(0xFFFF20u, 0u);
    sor1_w16(0xFF6020u, 0x6C0u);
    sor1_w16(0xFF6070u, 0x6C1u);
    (void)sor1_line_queue(TEXT_4, 0x2000u);
    if (!is_playing(2u)) sor1_w16(STEP, 0x5Eu);
    (void)player_among_best(PLAYER_1, SCORE_1);
}
/* Step $50 ($018708). */
static void end_player_2(void) {
    sor1_w8(0xFFFF23u, 0u);
    sor1_w16(0xFF6054u, 0x6C0u);
    sor1_w16(0xFF60A4u, 0x6C1u);
    (void)sor1_line_queue(TEXT_5, 0x2000u);
    if (player_among_best(PLAYER_2, SCORE_2) || sor1_r8(PLAYER_1) != 0u) sor1_w16(STEP, 0x5Eu);
}

/* @routine $0091CE
 * @inside $01833C
 * A frame of the bonuses after a stage, by the step $FFFB4C: the title, a line for each bonus,
 * then each counted down to the scores, and the next stage or the end ($24, or $1C with $FFDE10). */
void sor1_bonus_mode(void) {
    sor1_bonus_skip();
    const uint16_t step = sor1_r16(STEP);
    switch (step) {
    case 0x00u: case 0x5Au:
        if ((step == 0u ? sor1_fade_in_all() : sor1_fade_out()) != 0u) break;
        next_step();
        sor1_w16(0xFFFB0Cu, 0x40u);
        break;
    case 0x02u: title(); break;
    case 0x04u: case 0x14u: case 0x1Cu: case 0x24u: case 0x2Au: case 0x32u: case 0x38u: case 0x40u:
    case 0x4Au: case 0x52u: case 0x56u:
        sor1_w8(WAIT, 0x20u);
        next_step();
        break;
    case 0x06u: case 0x16u: case 0x1Eu: case 0x26u: case 0x2Cu: case 0x34u: case 0x3Au: case 0x42u:
    case 0x4Cu: case 0x54u: case 0x58u:
        sor1_w8(WAIT, (uint8_t)(sor1_r8(WAIT) - 1u));
        if (sor1_r8(WAIT) == 0u) next_step();
        break;
    case 0x08u: bonus_line(TEXT_1, BONUS_1); break;
    case 0x0Au: bonus_line(TEXT_2, BONUS_2); break;
    case 0x0Cu:
        bonus_line(TEXT_3, BONUS_3);
        if (sor1_r16(STAGE) != 7u) sor1_w16(STEP, 0x14u);
        break;
    case 0x0Eu:
        (void)sor1_line_queue(TEXT_HEAD, 0x2000u);
        if (!is_playing(1u)) next_step();
        break;
    case 0x10u:
        bonus_line(TEXT_4, BONUS_4);
        if (!is_playing(2u)) next_step();
        break;
    case 0x12u: bonus_line(TEXT_5, BONUS_5); break;
    case 0x18u: bonus_line_lit(TEXT_1, BONUS_1); break;
    case 0x1Au: count_both(BONUS_1, 1u); break;
    case 0x20u: (void)sor1_line_queue(TEXT_1, 0x2000u); break;
    case 0x22u: bonus_line_lit(TEXT_2, BONUS_2); break;
    case 0x28u:
        if (sor1_r16(TIME) != 0u) {
            sor1_decimal_add(TIME + 2u, 0x0Cu);
            sor1_panel_number(TIME + 1u);
            sor1_bonus_sound();
        }
        count_both(BONUS_2, 2u);
        break;
    case 0x2Eu: (void)sor1_line_queue(TEXT_2, 0x2000u); break;
    case 0x30u: bonus_line_lit(TEXT_3, BONUS_3); break;
    case 0x36u: count_both(BONUS_3, 3u); break;
    case 0x3Cu:
        (void)sor1_line_queue(TEXT_3, 0x2000u);
        if (sor1_r16(STAGE) != 7u) sor1_w16(STEP, 0x52u);
        else if (!is_playing(1u)) sor1_w16(STEP, 0x48u);
        break;
    case 0x3Eu: bonus_line_lit(TEXT_4, BONUS_4); break;
    case 0x44u: count_one(BONUS_4, 4u); break;
    case 0x46u: end_player_1(); break;
    case 0x48u: bonus_line_lit(TEXT_5, BONUS_5); break;
    case 0x4Eu: count_one(BONUS_5, 5u); break;
    case 0x50u: end_player_2(); break;
    case 0x5Cu:
        if (sor1_r16(STAGE) != 7u) {
            sor1_w16(STAGE, (uint16_t)(sor1_r16(STAGE) + 1u));
            sor1_w16(MODE, 0x28u);
        } else sor1_w16(MODE, sor1_r8(0xFFDE10u) != 0u ? 0x1Cu : 0x24u);
        break;
    case 0x5Eu: {
        const bool one = sor1_player_out_done(PLAYER_1), two = sor1_player_out_done(PLAYER_2);
        if (one && two) sor1_w16(STEP, 0x56u);
        break;
    }
    default: sor1_outside_slice(0x01834Eu); break; /* past the table at $018350 */
    }
}

/* @routine $0091A0
 * Start the bonuses after a stage with the display off, then their first frame. */
void sor1_bonus_mode_start(void) {
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);
    sor1_vram_c000_clear();
    sor1_vram_e000_clear();
    sor1_planes_data_clear();
    sor1_bonus_start();
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);
    if (sor1_r8(PLAYING) == 0u) { /* the original crashes here ($0182FC); this is a game over's way out (D-143) */
        sor1_sound_queue(0xE1u);
        sor1_w16(MODE, 0x0Cu);
        return;
    }
    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));
    sor1_bonus_mode();
}
