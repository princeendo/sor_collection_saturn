/* Batch 24: how enemies turn to a player and take a throw's damage, whom one picks, the
 * boxes of text in stage 8, and objects that fall and bounce. */
#include "sor1_game.h"

enum { VDP_CTRL = 0xC00004 };

/* @routine $016294
 * The player an object goes for (A1), kept in +$72; with +$66 set, the object at +$64.
 * +$79 becomes 1 when that player's state is one sor1_note_state() knows. With two in the
 * game, in this order: one in such a state, player 1 first; one within $12 in depth and
 * nearer than $68 (player 1; $78 for player 2) in X while the other is $78 ($68) or more
 * away, with $78 in +$7B; by +$5D, player 1 for 1 and player 2 above; the one that
 * does not face the object when the other does; the one kept while +$78 is set; the farther in X when both face it,
 * the nearer when none does.
 * The original has player 2's depth, a byte, in a word whose high byte is `over`, the one
 * its caller leaves in D7: $FF after $017F2E looked for a partner in vain. */
uint32_t sor1_player_pick(uint32_t object, uint8_t over) {
    const uint8_t playing = sor1_r8(0xFFFF18u);
    bool second = playing == 2u;
    sor1_w8(object + 0x79u, 0u);
    if (sor1_r8(object + 0x66u) != 0u) return 0xFF0000u | sor1_r16(object + 0x64u);
    if (!second) sor1_note_state(object, sor1_r8(0xFFB830u));
    if (playing >= 2u && sor1_r8(object + 0x79u) == 0u) {
        sor1_note_state(object, sor1_r8(0xFFB8B0u));
        second = true;
    }
    if (playing > 2u && sor1_r8(object + 0x79u) == 0u) {
        const uint16_t x = sor1_r16(object + 0x10u);
        uint16_t depth1, depth2;
        bool facing1, facing2;
        const uint16_t far2 = sor1_player_apart(object, 0xFFB880u, x, &depth2, &facing2);
        const uint16_t far1 = sor1_player_apart(object, 0xFFB800u, x, &depth1, &facing1);
        const uint8_t kind = sor1_r8(object + 0x5Du);
        depth2 = (uint16_t)(over << 8 | (depth2 & 0xFFu));
        if (far1 < 0x68u ? far2 >= 0x78u && depth1 < 0x12u : far2 < 0x78u && depth2 < 0x12u) {
            sor1_w8(object + 0x7Bu, 0x78u);
            second = far1 >= 0x68u;
        } else if (kind != 0u) {
            second = kind != 1u;
        } else if (facing1 != facing2) {
            second = facing1;
        } else if (sor1_r8(object + 0x78u) != 0u) {
            return 0xFF0000u | sor1_r16(object + 0x72u);
        } else {
            second = facing1 ? far2 >= far1 : far2 < far1;
        }
    }
    sor1_w16(object + 0x72u, second ? 0xB880u : 0xB800u);
    return second ? 0xFFB880u : 0xFFB800u;
}

/* @routine $0190E0
 * sor1_bands_scroll() for a plane's own X, with the lines at $FF5000. */
void sor1_bands_scroll_own(uint32_t plane) { sor1_bands_scroll(plane, 0xFF5000u, sor1_r16(plane + 2u)); }

/* @routine $011518
 * Six rows of two tiles from the address `tiles` (a signed word) to the VDP, the first at
 * the command `command`, each $80 bytes on. */
void sor1_tile_rows6_send(uint16_t tiles, uint32_t command) {
    uint32_t tile = (uint32_t)(int32_t)(int16_t)tiles;
    for (uint32_t i = 0; i < 6u; i++, command += 0x800000u) {
        sor1_dev_write(VDP_CTRL, command, 4u);
        tile = sor1_tile_send2(tile);
    }
}

/* @routine $002198
 * A player's blow in the air: unless a hit holds it still, it falls. The frames of who
 * (+$50) 2 step, up to 3. */
void sor1_air_blow(uint32_t player) {
    if (sor1_blow_holds(player)) return;
    sor1_gravity_slow_fall(player);
    if (sor1_r8(player + 0x50u) == 2u && sor1_r8(player + 0x0Au) != 3u) sor1_frame_step(player);
}

/* Turn a speed round when it is not the way `way` goes; true when turned. */
static bool speed_toward(uint32_t at, int16_t way) {
    if (((sor1_r16(at) ^ (uint16_t)way) & 0x8000u) == 0u) return false;
    sor1_w32(at, 0u - sor1_r32(at));
    return true;
}

/* @routine $01566E
 * Turn an object's speeds in X and depth toward the player it aims at; when X turns, it
 * and the object at +$50 face that way. */
void sor1_both_toward(uint32_t object) {
    int16_t depth;
    const int16_t way = sor1_aim_way(object, &depth);
    if (speed_toward(object + 0x1Cu, way)) sor1_both_face(object);
    (void)speed_toward(object + 0x20u, depth);
}

/* @routine $01572A
 * sor1_tile_animation(), then sor1_both_face(). */
void sor1_both_animation(uint32_t object, uint16_t tile, uint16_t offset) {
    sor1_tile_animation(object, tile, offset);
    sor1_both_face(object);
}

/* @routine $015704
 * Face an object and the one at +$50 toward the player it aims at. */
void sor1_both_look(uint32_t object) {
    int16_t depth;
    const uint32_t other = sor1_r16(object + 0x50u);
    const uint8_t left = sor1_aim_way(object, &depth) < 0 ? 2u : 0u;
    sor1_w8(object + 9u, (uint8_t)((sor1_r8(object + 9u) & 0xFDu) | left));
    sor1_w8(other + 9u, (uint8_t)((sor1_r8(other + 9u) & 0xFDu) | left));
}

/* Take `amount` from an object's strength (+$32); with none left, +$5B is 0 and the state
 * (+$30) `state`: true. */
static bool beaten(uint32_t object, uint16_t amount, uint8_t state) {
    const int32_t left = (int16_t)sor1_r16(object + 0x32u) - (int16_t)amount;
    sor1_w16(object + 0x32u, (uint16_t)left);
    if (left > 0) return false;
    sor1_w8(object + 0x5Bu, 0u);
    sor1_w8(object + 0x30u, state);
    return true;
}

/* @routine $015632
 * Take `amount` from an object's strength; with none left it is thrown, in state 6. */
void sor1_hurt_thrown(uint32_t object, uint16_t amount) {
    if (beaten(object, amount, 6u)) sor1_thrown_speed(object);
}

/* @routine $01296A
 * An object in the air above $A0 ($A8 in stage 8) moves, with +$5E and +$62 added to its
 * speeds in X and height. On the floor it sounds and goes up again at an eighth of its
 * speed, or at one pixel a frame or less it lies: +$5B is 3, for $1E frames (+$54). */
void sor1_bounce(uint32_t object) {
    const int16_t floor = sor1_r16(0xFFFF02u) == 7u ? 0xA8 : 0xA0;
    if (floor > (int16_t)sor1_r16(object + 0x18u)) {
        sor1_w32(object + 0x1Cu, sor1_r32(object + 0x1Cu) + sor1_r32(object + 0x5Eu));
        sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + sor1_r32(object + 0x62u));
        sor1_move(object);
        return;
    }
    sor1_w16(object + 0x18u, (uint16_t)floor);
    sor1_w16(object + 0x1Au, 0u);
    sor1_sound_queue(0xA3u);
    const int32_t speed = (int32_t)sor1_r32(object + 0x24u);
    if (speed > 0x10000) {
        sor1_w32(object + 0x24u, (uint32_t)(-speed >> 3));
        sor1_move(object);
    } else {
        sor1_w32(object + 0x24u, 0u);
        sor1_w16(object + 0x54u, 0x1Eu);
        sor1_w8(object + 0x5Bu, 3u);
    }
}

/* @routine $017924 */
void sor1_speed_60_2(uint32_t object) { sor1_speed_60(object, 2u); }
/* @routine $017928 */
void sor1_speed_60_3(uint32_t object) { sor1_speed_60(object, 3u); }

/* @routine $006312
 * An object that falls until it is on the ground or +$7C is set. Then it is hidden (bit 0
 * of +1), in state 6 with 1 in +$56, an object of type $0C (when one is free) takes its
 * place, with animation 4, and it leaves the list at $FFFB24. */
void sor1_fall_break(uint32_t object) {
    if (sor1_r8(object + 0x7Cu) == 0u) {
        uint16_t height;
        sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + 0xA800u);
        if (sor1_ground_here(object, &height) == 0u) {
            sor1_move(object);
            return;
        }
    }
    uint32_t made;
    sor1_w8(object + 1u, sor1_r8(object + 1u) | 1u);
    sor1_w8(object + 0x30u, 6u);
    sor1_w8(object + 0x56u, 1u);
    if (sor1_free_c900(&made)) {
        sor1_w8(made, 0x0Cu);
        for (uint32_t i = 0x10u; i < 0x1Cu; i += 4u) sor1_w16(made + i, sor1_r16(object + i));
        sor1_w16(made + 8u, 4u);
        sor1_w8(made + 0x56u, 4u);
    }
    sor1_list_leave(object);
}

/* @routine $0125FA */
void sor1_tilemap_2(void) { sor1_tilemaps(2u); }
/* @routine $012604 */
void sor1_tilemap_8(void) { sor1_tilemaps(8u); }

/* @inside $0121F2
 * Four lines of `count` cells at `to` from `text`; with bit 7 of $FFFF44 set, eight in
 * another font. */
void sor1_text_lines(uint32_t text, uint32_t to, uint32_t count) {
    const bool other = (sor1_r8(0xFFFF44u) & 0x80u) != 0u;
    for (uint32_t i = 0; i < (other ? 8u : 4u); i++, to += count * 2u) {
        text = sor1_text_line(text, to, count, other ? 0x87C0u : 0x84C0u, 0x86D7u);
    }
}

/* @routine $0121B0
 * Queue a box of text three cells wide at $FFDE20, with 2 in $FFDE02: a VDP command, by
 * whether only player 1 is in the game, two words of 2, and its lines. */
void sor1_text_narrow(uint32_t text) {
    sor1_w16(0xFFDE02u, 2u);
    sor1_w32(0xFFDE20u, sor1_r8(0xFFFF18u) == 1u ? 0x52860003u : 0x52C80003u);
    sor1_w32(0xFFDE24u, 0x00020002u);
    sor1_text_lines(text, 0xFFDE28u, 3u);
}

/* @routine $01401E
 * Turn an object's speeds in X and depth toward the player it aims at. */
void sor1_toward(uint32_t object) {
    int16_t depth;
    const int16_t way = sor1_aim_way(object, &depth);
    (void)speed_toward(object + 0x1Cu, way);
    (void)speed_toward(object + 0x20u, depth);
}

/* Make an object of `type` at another's place. */
static void make_at(uint32_t made, uint8_t type, uint32_t object) {
    sor1_w8(made, type);
    for (uint32_t i = 0x10u; i < 0x1Cu; i += 4u) sor1_w32(made + i, sor1_r32(object + i));
}

/* @routine $013CFA
 * At each new even frame (+$5A keeps the last) of an object make one of type $36, with
 * half the frame's number in +$58, and one of type $37, with 7 less that; +$59 is set in
 * the first when the object faces left, else in the second. */
void sor1_make_36_37(uint32_t object) {
    const uint8_t frame = sor1_r8(object + 0x0Au);
    const bool left = (sor1_r8(object + 9u) & 2u) != 0u;
    uint32_t made;
    if (frame == sor1_r8(object + 0x5Au)) return;
    sor1_w8(object + 0x5Au, frame);
    if ((frame & 1u) != 0u || !sor1_enemy_free(&made)) return;
    make_at(made, 0x36u, object);
    sor1_w8(made + 0x58u, frame >> 1);
    if (left) sor1_w8(made + 0x59u, 1u);
    if (!sor1_enemy_free(&made)) return;
    make_at(made, 0x37u, object);
    sor1_w8(made + 0x58u, (uint8_t)(7u - (frame >> 1)));
    if (!left) sor1_w8(made + 0x59u, 1u);
}

/* @routine $013FFC
 * Whether an object's screen X (+$28) is under $120 (D0), and in `low` whether its screen
 * Y (+$2C) is under $139 (D1). */
bool sor1_screen_part(uint32_t object, bool *low) {
    *low = (int16_t)(uint16_t)(sor1_r16(object + 0x2Cu) - 0x121u) < 0x18;
    return (int16_t)(uint16_t)(sor1_r16(object + 0x28u) - 0xA0u) < 0x80;
}

/* @routine $013F9A
 * Take the +$34 of the object `by` from an object's strength; with none left it goes to
 * state $E. */
void sor1_hurt_by(uint32_t object, uint32_t by) { (void)beaten(object, sor1_r8(by + 0x34u), 0x0Eu); }

/* @routine $013FB4
 * Send an object up at 8 pixels a frame and in X at 4, with $0.30 more each frame (+$5E),
 * the way the player at +$5C faces. */
void sor1_thrown_away(uint32_t object) {
    const bool left = (sor1_r8(sor1_r16(object + 0x5Cu) + 9u) & 2u) != 0u;
    sor1_w32(object + 0x5Eu, left ? 0u - 0x3000u : 0x3000u);
    sor1_w32(object + 0x24u, 0xFFF80000u);
    sor1_w32(object + 0x1Cu, left ? 0u - 0x40000u : 0x40000u);
}

/* @routine $012766
 * Clear a player's bit (7, or 6 for player 2) in the first byte of the ten rows of 12
 * bytes at $FFFF4A. */
void sor1_marks_clear(uint32_t player) {
    const uint8_t keep = (player & 0xFFFFu) == 0xB800u ? 0x7Fu : 0xBFu;
    for (uint32_t i = 0; i < 10u; i++) sor1_w8(0xFFFF4Au + i * 12u, sor1_r8(0xFFFF4Au + i * 12u) & keep);
}
