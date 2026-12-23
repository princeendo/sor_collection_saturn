/* Batch 27: the patterns and colours of the next enemy, hits between objects, what a
 * container drops and a pick-up gives, a player's new state and a boss's animation. */
#include "sor1_game.h"

/* The row of a record's +3 (low digit) in the table of single objects at $01C3A8. */
static uint32_t single_row(uint8_t number) { return 0x01C3A8u + (number & 0x0Fu) * 6u; }

/* @routine $000966
 * Find room for the patterns of the next object, whose record is at `record`: an enemy
 * takes one of the three places ($FFFA60, used by the counts at $FFFA65) that holds its
 * patterns already, or the first that is free. While $FFFA63 or bit 6 of $FFFA05 is set only
 * the first will do, and none if $FFFA63 is $1E. Stage 1 begins with the second. Another
 * object has the place $FFFA63 to itself, and needs $FFFA66-$FFFA68 free if it does not hold
 * its patterns (if it does, bit 5 of $FFFA05 is set). The place, 2 for the first, goes to
 * $FFFB3A ($FF for the other objects), the patterns to $FFFB3B, the number of their list to
 * $FFFB38. False when there is no room. */
bool sor1_next_patterns(uint32_t record) {
    const uint8_t *next = sor1_data(record, 4u);
    const uint8_t type = next[0] & 0x7Fu;
    if (sor1_not_enemy(type)) {
        const uint8_t art = sor1_data(single_row(next[3]) + 1u, 1u)[0];
        if (art == sor1_r8(0xFFFA63u)) {
            sor1_w8(0xFFFA05u, sor1_r8(0xFFFA05u) | 0x20u);
        } else if ((sor1_r8(0xFFFA68u) | sor1_r8(0xFFFA66u) | sor1_r8(0xFFFA67u)) != 0u) {
            return false;
        }
        sor1_w8(0xFFFB3Au, 0xFFu);
        sor1_w8(0xFFFB3Bu, art);
        sor1_w16(0xFFFB38u, art);
        return true;
    }
    const uint8_t art = sor1_data(0x000A4Eu + type - 0x20u, 1u)[0];
    uint32_t place = sor1_r16(0xFFFF02u) == 0u ? 1u : 0u, places = 3u;
    if ((sor1_r8(0xFFFA05u) & 0x40u) != 0u || sor1_r8(0xFFFA63u) != 0u) {
        if (sor1_r8(0xFFFA63u) == 0x1Eu) return false;
        place = 0u;
        places = 1u;
    }
    uint32_t at = place;
    while (at < places && sor1_r8(0xFFFA60u + at) != art) at++;
    if (at == places) {
        at = place;
        while (at < places && sor1_r8(0xFFFA65u + at) != 0u) at++;
        if (at == places) return false;
    }
    sor1_w8(0xFFFB3Au, (uint8_t)(2u - at));
    sor1_w8(0xFFFB3Bu, art);
    sor1_w16(0xFFFB38u, (uint8_t)((art - 1u) * 3u + (2u - at) + 0x0Bu));
    return true;
}

/* @routine $000A66
 * The same for its colours: the palettes $FFFA6A and $FFFA6B, used by the counts from
 * $FFFA6D, or, for the enemies marked with bit 7, $FFFA6C. While $FFFA63 or bit 6 of $FFFA05
 * is set only the second will do. Another object takes the third, if it holds the colours or
 * the first and the third are free, and writes them to $FFFA6A too. The palette goes to $FFFB3C, the colours to
 * $FFFB3D and their address to $FFFC30. False when there is no room. */
bool sor1_next_colours(uint32_t record) {
    const uint8_t *next = sor1_data(record, 4u);
    const uint8_t type = next[0] & 0x7Fu;
    if (sor1_not_enemy(type)) {
        const uint8_t colours = next[3];
        sor1_w8(0xFFFB3Cu, 2u);
        if (colours != sor1_r8(0xFFFA6Cu) && (sor1_r8(0xFFFA6Du) | sor1_r8(0xFFFA6Fu)) != 0u) return false;
        sor1_w8(0xFFFB3Du, colours);
        sor1_w8(0xFFFA6Au, colours);
        const uint32_t list = sor1_be32(sor1_data(single_row(colours) + 2u, 4u));
        sor1_w32(0xFFFC30u, sor1_be32(sor1_data(list + (colours >> 4) * 4u, 4u)));
        return true;
    }
    uint8_t colours = (uint8_t)(sor1_data(0x000A5Au + type - 0x20u, 1u)[0] + next[3]);
    const bool third = (colours & 0x80u) != 0u;
    const bool second = (sor1_r8(0xFFFA05u) & 0x40u) != 0u || sor1_r8(0xFFFA63u) != 0u;
    colours &= 0x7Fu;
    if (third && second) return false;
    const uint32_t first = third ? 2u : second ? 1u : 0u, end = third ? 3u : 2u;
    uint32_t at = first;
    while (at < end && sor1_r8(0xFFFA6Au + at) != colours) at++;
    if (at == end) {
        at = first;
        while (at < end && sor1_r8(0xFFFA6Du + at) != 0u) at++;
        if (at == end) return false;
    }
    sor1_w8(0xFFFB3Cu, (uint8_t)at);
    sor1_w8(0xFFFB3Du, colours);
    /* Tables of word offsets, each from its own start: by the colours, then by the palette. */
    uint32_t list = 0x01FACCu + (uint8_t)(colours * 2u);
    list = 0x01FACCu + (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(list, 2u));
    if (at != 2u) list += (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(list + at * 2u, 2u));
    sor1_w32(0xFFFC30u, list);
    return true;
}

/* @routine $007E54
 * Take out what a container holds (+$41, from 1): an object of the type in the table at
 * $007E86, where the container is, in the first free place. The original leaves D6 as it
 * was; $006CCA goes on with it. */
void sor1_drop_held(uint32_t object) {
    const uint8_t held = sor1_r8(object + 0x41u);
    if (held == 0u) return;
    sor1_w8(object + 0x41u, 0u);
    uint32_t made;
    if (!sor1_free_cd00(&made) && !sor1_free_d080(&made)) return;
    sor1_place_copy(object, made);
    sor1_w8(made, sor1_data(0x007E85u + held, 1u)[0]);
}

/* @routine $00ABF8
 * Whether box `other_box` (D0) of `other` meets box `box` (D1) of an object, in X, depth and
 * height. The boxes are at $01A68E, five bytes each, but the object's at $01ABA8 for type
 * $58. The original also leaves 2 in D6, or 0 when the object is left of the other: callers
 * of $00AA22 read it, and can compare the two again. */
bool sor1_boxes_meet(uint32_t object, uint32_t other, uint16_t other_box, uint16_t box) {
    const uint32_t a = 0x01A68Eu + (uint32_t)(int32_t)(int16_t)(uint16_t)(other_box * 5u);
    const uint32_t b = (sor1_r8(object) == 0x58u ? 0x01ABA8u : 0x01A68Eu) + (uint32_t)(int32_t)(int16_t)(uint16_t)(box * 5u);
    const uint32_t depths = 0x01AB8Eu;
    sor1_left_d2 = box;
    return sor1_spans_meet(sor1_r16(other + 0x10u), a, sor1_r16(object + 0x10u), b) &&
           sor1_spans_meet(sor1_r16(other + 0x14u), depths + sor1_data(a + 2u, 1u)[0] * 2u, sor1_r16(object + 0x14u),
                           depths + sor1_data(b + 2u, 1u)[0] * 2u) &&
           sor1_spans_meet(sor1_r16(other + 0x18u), a + 3u, sor1_r16(object + 0x18u), b + 3u);
}

/* @routine $0069B6
 * Let an object fall 3 pixels, or, on the ground, go to the next state (+$30). */
void sor1_state_fall_3(uint32_t object) {
    uint16_t height;
    if (sor1_ground_here(object, &height) != 0u) {
        sor1_w8(object + 0x30u, sor1_r8(object + 0x30u) + 1u);
        return;
    }
    sor1_w16(object + 0x24u, 3u);
    sor1_move(object);
}

/* @routine $009800
 * Send an object at `speed` (D6) to the place `beyond` (D3) pixels from its target (+$42):
 * to the right of it if the object faces left, else to the left. */
void sor1_go_by_target(uint32_t object, uint16_t beyond, uint16_t speed) {
    const uint32_t target = sor1_r16(object + 0x42u);
    if ((sor1_r8(object + 9u) & 2u) == 0u) beyond = (uint16_t)-beyond;
    uint32_t speed_x, speed_z;
    sor1_speed_to((uint16_t)(sor1_r16(target + 0x10u) + beyond), sor1_r16(target + 0x14u), sor1_r16(object + 0x10u),
                  sor1_r16(object + 0x14u), speed, &speed_x, &speed_z);
    sor1_w32(object + 0x1Cu, speed_x);
    sor1_w32(object + 0x20u, speed_z);
}

/* @routine $002DF0
 * Put a player in state `state` (+$30), if it is not in it: its animation (the table at
 * $002F2C), frame time, speed and flags; bit 1 of +$58 asks for the frame and time kept at
 * +$5A and +$5B. In any case $002E32 looks at the weapon. */
void sor1_state_go(uint32_t player, uint8_t state) {
    if (sor1_r8(player + 0x30u) != state) {
        sor1_w8(player + 0x30u, state);
        sor1_state_animation(player, sor1_r32(player + 4u), sor1_data(0x002F2Cu + state, 1u)[0]);
        sor1_frame_time(player);
        sor1_state_speed(player);
        sor1_state_flags(player);
        const uint8_t flags = sor1_r8(player + 0x58u);
        sor1_w8(player + 0x58u, flags & 0xFDu);
        if ((flags & 2u) != 0u) {
            sor1_w8(player + 0x0Au, sor1_r8(player + 0x5Au));
            sor1_w8(player + 0x0Du, sor1_r8(player + 0x5Bu));
        }
    }
    sor1_weapon_animation(player);
}

/* @routine $0069E6
 * Give a player what a pick-up holds (+$50): 0 and 1 all or a quarter of the strength, 2 a
 * life, 3 a special attack, 4 and 5 score, each with its sound. */
void sor1_pickup_give(uint32_t pickup, uint32_t player) {
    const bool first = (player & 0xFFFFu) == 0xB800u;
    const uint8_t kind = sor1_r8(pickup + 0x50u);
    switch (kind) {
    case 0u:
    case 1u:
        sor1_strength_add(player, kind == 0u ? 0x50u : 0x14u);
        sor1_sound_queue(0xBBu);
        break;
    case 2u:
        sor1_sound_queue(0xBEu);
        sor1_decimal_add(first ? 0xFFFF21u : 0xFFFF24u, 0u);
        sor1_panel_counts(player);
        break;
    case 3u:
        sor1_pickup_sound();
        sor1_decimal_add(first ? 0xFFFF22u : 0xFFFF25u, 0u);
        sor1_panel_counts(player);
        break;
    case 4u:
    case 5u:
        sor1_score_add_entry(first ? 0xFFFF0Cu : 0xFFFF14u, kind == 4u ? 0x0Eu : 0x0Au);
        sor1_pickup_sound();
        break;
    default:
        break;
    }
}

/* @routine $01588A
 * Start animation `offset` of a boss's type (the table at $0158B4), turned left (bit 1)
 * when its target is there (+$60). */
void sor1_boss_animation_face(uint32_t boss, uint16_t offset) {
    const uint32_t table = 0x0158B4u + (uint32_t)(int32_t)((sor1_r8(boss) - 0x55) * 4);
    if (sor1_r8(boss + 0x60u) != 0u) offset |= 2u;
    sor1_animation_start(boss, sor1_be32(sor1_data(table, 4u)), offset);
}
