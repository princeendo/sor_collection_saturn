/* Batch 23: enemies put on the street, a player that is hurt or holds an enemy, falls,
 * and the scores and bonuses at the end of a stage. */
#include "sor1_game.h"

enum { VDP_CTRL = 0xC00004 };

/* @routine $000C60
 * Put the enemy of the six bytes at `record` in `object`, one more at $FFFB1E: its type
 * (less bit 7), +$40, +$41, +$49, the low byte of its depth, and its side: 0 right of the screen, else
 * left. Its height is the ground's, before X is set; $88 in stage 7. Returns the address
 * after the record (A2). */
uint32_t sor1_enemy_put(uint32_t record, uint32_t object) {
    const uint8_t *data = sor1_data(record, 6u);
    const uint16_t stage = sor1_r16(0xFFFF02u);
    uint16_t height = 0x88u;
    sor1_w16(0xFFFB1Eu, (uint16_t)(sor1_r16(0xFFFB1Eu) + 1u));
    sor1_w8(object, data[0] & 0x7Fu);
    sor1_w8(object + 0x40u, data[1]);
    sor1_w8(object + 0x41u, data[2]);
    sor1_w8(object + 0x49u, data[3]);
    sor1_w8(object + 0x15u, data[4]);
    if (stage == 4u) sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x10u);
    if (stage != 6u) (void)sor1_ground_here(object, &height);
    sor1_w16(object + 0x18u, height);
    const uint16_t camera = sor1_r16(0xFFE002u);
    sor1_w16(object + 0x10u, (uint16_t)(data[5] != 0u ? camera - 8u : camera + 0x148u));
    return record + 6u;
}

/* @routine $00352E
 * Take `amount` from a player's strength; clears +$56 and bit 2 of +$4B. True when none
 * is left (Z clear). */
bool sor1_player_hurt(uint32_t player, uint16_t amount) {
    sor1_w8(player + 0x56u, 0u);
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) & 0xFBu);
    sor1_strength_add(player, (uint16_t)(0u - amount));
    return sor1_r16(player + 0x32u) == 0u;
}

/* @routine $00A378
 * Put an object with the player at +$3E: from `list`, by who the player is and the
 * player's frame, an offset in X (the other way when the object faces left) and one up,
 * and the object's frame. Over ground of height 0 it stays at the player's X. A frame
 * of $80 and up ends the hold: true (N set); $99 is not set as a frame. */
bool sor1_held_follow(uint32_t object, uint32_t list) {
    const uint32_t player = sor1_r16(object + 0x3Eu);
    const uint32_t rows = list + sor1_data(list + sor1_r8(player + 0x50u), 1u)[0];
    const uint8_t *row = sor1_data(rows + sor1_r8(player + 0x0Au) * 3u, 3u);
    const int32_t dx = (sor1_r8(object + 9u) & 2u) != 0u ? -(int8_t)row[0] : (int8_t)row[0];
    uint16_t height;
    sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(player + 0x10u) + dx));
    sor1_w16(object + 0x18u, (uint16_t)(sor1_r16(player + 0x18u) - (int8_t)row[1]));
    (void)sor1_ground_here(object, &height);
    if (height == 0u) sor1_w16(object + 0x10u, sor1_r16(player + 0x10u));
    if (row[2] != 0x99u) sor1_w8(object + 0x0Au, row[2]);
    return row[2] >= 0x80u;
}

/* @routine $0023D6
 * A player's state that steps its frames up to 4: there it goes back to frame 3, for 2
 * frames, and to the state 8 further on. */
void sor1_state_to_frame_4(uint32_t player) {
    sor1_frame_step(player);
    if (sor1_r8(player + 0x0Au) != 4u) return;
    sor1_w8(player + 0x30u, (uint8_t)(sor1_r8(player + 0x30u) + 8u));
    sor1_w8(player + 0x0Du, 2u);
    sor1_w8(player + 0x0Au, 3u);
    sor1_w8(player + 0x51u, 1u);
}

/* @routine $005CE4
 * An object that falls, off the list at $FFFB24: above the ground it moves; on it, it
 * is put at the ground's height and stops, in state 1 with animation 0. Where that height is
 * 0, that is only once it is below the stage's height in the table at $005D24. */
void sor1_fall_land(uint32_t object) {
    uint16_t height;
    sor1_list_leave(object);
    sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + 0x8800u);
    if (sor1_ground_here(object, &height) == 0u) {
        sor1_move(object);
        return;
    }
    if (height == 0u) {
        height = sor1_be16(sor1_data(0x005D24u + sor1_r16(0xFFFF02u) * 2u, 2u));
        if (height >= sor1_r16(object + 0x18u)) return;
    }
    sor1_w16(object + 0x18u, height);
    sor1_w8(object + 0x30u, 1u);
    sor1_w16(object + 8u, 0u);
    sor1_w8(object + 0x0Au, 0u);
    sor1_stop(object);
}

/* @routine $002AA0
 * A jump to $0038AE, for the players' states. */
void sor1_state_gravity_slow_fall(uint32_t player) { sor1_gravity_slow_fall(player); }

/* @routine $018824
 * Send the six digits of the bonus $FFFA50 names (1 to 5: three BCD bytes from $FFFC3D,
 * 4 further on each) to the VDP, and clear $FFFA50. */
void sor1_bonus_send(void) {
    static const uint32_t places[5] = {0x462A0003u, 0x472A0003u, 0x482A0003u, 0x4AAA0003u, 0x4BAA0003u};
    const uint32_t bonus = sor1_r8(0xFFFA50u);
    if (bonus == 0u) return;
    sor1_w8(0xFFFA50u, 0u);
    sor1_dev_write(VDP_CTRL, places[bonus - 1u], 4u);
    for (uint32_t i = 0; i < 3u; i++) sor1_digits_send(sor1_r8(0xFFFC39u + bonus * 4u + i), 0x47DBu);
}

/* Add the three bonuses that end at $FFFC40, $FFFC44 and $FFFC48 to a score. */
static void bonuses_add(uint32_t score_end) {
    for (uint32_t from = 0xFFFC40u; from <= 0xFFFC48u; from += 4u) sor1_score_add(score_end, from);
}

/* @routine $0188BE
 * Start, pressed by a player in the game as the bonuses are counted ($FFFB4C from $14 to
 * $51, but not in stage 8), ends the count: the time shows the byte at $FFFB00, and all bonuses go to the
 * scores at once. The original also has the two steps of $018970 for stage 8 after player
 * 1's part, which this test of the stage keeps from running. */
void sor1_bonus_skip(void) {
    const uint16_t step = sor1_r16(0xFFFB4Cu);
    const uint8_t playing = sor1_r8(0xFFFF18u);
    if (sor1_r16(0xFFFF02u) == 7u || step < 0x14u || step >= 0x52u) return;
    const uint8_t pads = (uint8_t)(((playing & 1u) != 0u ? sor1_r8(0xFFFC04u) : 0u) | ((playing & 2u) != 0u ? sor1_r8(0xFFFC08u) : 0u));
    if ((pads & 0x80u) == 0u) return;
    sor1_panel_number(0xFFFB00u);
    sor1_w8(0xFFFA4Fu, 2u);
    sor1_w16(0xFFFB4Cu, 0x52u);
    if ((playing & 2u) != 0u) sor1_bonus_add_second();
    if ((playing & 1u) != 0u) bonuses_add(0xFFFF0Cu);
}

/* @routine $018970
 * Add the bonuses to player 2's score; in stage 8 also the one that ends at $FFFC50, with
 * two cells of the panel's map. */
void sor1_bonus_add_second(void) {
    bonuses_add(0xFFFF14u);
    if (sor1_r16(0xFFFF02u) != 7u) return;
    sor1_w16(0xFF6054u, 0x06C0u);
    sor1_w16(0xFF60A4u, 0x06C1u);
    sor1_score_add(0xFFFF14u, 0xFFFC50u);
}

/* @routine $018A96
 * Send the scores of the players in the game to the VDP. */
void sor1_scores_send(void) {
    const uint8_t playing = sor1_r8(0xFFFF18u);
    if ((playing & 1u) != 0u) sor1_score_send(false);
    if ((playing & 2u) != 0u) sor1_score_send(true);
}

/* @inside $01850C
 * The six digits of the three BCD bytes at `bonus` as the last cells but four of the line
 * that ends at `end`. */
void sor1_bonus_digits(uint32_t end, uint32_t bonus, uint16_t add) {
    for (uint32_t i = 0; i < 3u; i++) sor1_digits_cells(sor1_r8(bonus + i), end - 20u + i * 4u, add);
}

/* @routine $018500
 * The digits of a bonus, unless it is 0. */
void sor1_bonus_cells(uint32_t end, uint32_t bonus) {
    if (sor1_r32(bonus - 1u) != 0u) sor1_bonus_digits(end, bonus, 0x27DBu);
}

/* @routine $01852C
 * sor1_line_queue() in palette 2. */
uint32_t sor1_line_queue_2(uint32_t text) { return sor1_line_queue(text, 0x4000u); }
