/* Batch 64: larger things: the special attacks' cars and shells, the window and the wall that
 * break in stage 8, and the press of stage 6. */
#include "sor1_game.h"

enum { STATE = 0x30, VRAM_BUFFER = 0xFF8000 };

static void bits_set(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void bits_clear(uint32_t object, uint8_t bits) {
    sor1_w8(object + 1u, (uint8_t)(sor1_r8(object + 1u) & ~(uint32_t)bits));
}
static void add16(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }
static void add32(uint32_t at, uint32_t add) { sor1_w32(at, sor1_r32(at) + add); }
static void next_state(uint32_t object) { sor1_w8(object + STATE, sor1_r8(object + STATE) + 1u); }
static bool count8(uint32_t at) {
    const uint8_t left = (uint8_t)(sor1_r8(at) - 1u);
    sor1_w8(at, left);
    return left == 0u;
}
static bool count16(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left == 0u;
}
/* A new object: its type, and the place of another. */
static void made_at(uint32_t made, uint8_t type, uint32_t object) {
    sor1_w8(made, type);
    sor1_w16(made + 0x10u, sor1_r16(object + 0x10u));
    sor1_w16(made + 0x18u, sor1_r16(object + 0x18u));
    sor1_w16(made + 0x14u, sor1_r16(object + 0x14u));
}
/* With the camera: an object keeps its place on the screen. */
static void with_camera(uint32_t object) { add16(object + 0x10u, (uint16_t)(sor1_r16(0xFFE002u) - sor1_r16(0xFFE006u))); }

/* @inside $00599E: parts (+$B) start in the states and animations of the tables at $005A04 and,
 * with $FFFA1C set, $005A0C. The car itself waits for the pattern queue ($FFDCD0). */
static void car_start(uint32_t object) {
    const uint8_t part = sor1_r8(object + 0x0Bu);
    const bool second = sor1_r8(0xFFFA1Cu) != 0u;
    if (part == 0u && sor1_r32(0xFFDCD0u) != 0u) {
        bits_set(object, 1u);
        return;
    }
    sor1_stage_flags(object);
    if (part == 0u) {
        sor1_state_next_0(object, 0x070A78u, 0x025Cu);
        bits_set(object, 1u);
        sor1_patterns_add(0u);
        sor1_patterns_add(second ? 0x0Au : 9u);
        return;
    }
    const uint8_t *from = sor1_data((second ? 0x005A0Au : 0x005A02u) + part * 2u, 2u);
    sor1_w8(object + STATE, from[0]);
    sor1_animation_set(object, 0x070A78u, from[1], 0x025Cu);
}

/* @inside $005A12 */
static void car_drive(uint32_t object) {
    if (sor1_r32(0xFFDCD0u) != 0u) return;
    sor1_sound_queue(0xCEu);
    (void)sor1_palette_load(0x005A78u);
    next_state(object);
    bits_clear(object, 1u);
    sor1_w16(object + 0x1Cu, 0x18u);
    uint32_t made;
    (void)sor1_free_d980(&made); /* the original takes the address after the last when none is free */
    (void)sor1_fill128(made, 0u);
    made_at(made, 5u, object);
    add16(made + 0x14u, 4u);
    bits_set(made, 4u);
    sor1_w8(made + 0x0Bu, 1u);
    sor1_w16(made + 0x50u, (uint16_t)object);
    sor1_w16(object + 0x50u, (uint16_t)made);
}

/* @inside $005A96 */
static void car_brake(uint32_t object) {
    add32(object + 0x1Cu, 0xFFFEA000u);
    sor1_move(object);
    if ((int16_t)(uint16_t)(sor1_r16(0xFFE002u) + 0x80u) >= (int16_t)sor1_r16(object + 0x10u)) return;
    sor1_sound_queue(0xAEu);
    next_state(object);
    sor1_w16(object + 0x52u, 0x14u);
    bits_clear(sor1_r16(object + 0x50u), 4u);
}

/* @inside $005ACC */
static void car_shell_send(uint32_t object) {
    if (!count16(object + 0x52u)) return;
    next_state(object);
    uint32_t made;
    (void)sor1_free_d100(&made);
    made_at(made, 5u, object);
    add16(made + 0x18u, 0xFFF0u);
    sor1_w16(made + 0x60u, (uint16_t)(sor1_r16(object + 0x18u) - 0x20u));
    add16(made + 0x14u, 0xFFFCu);
    sor1_w8(made + 0x0Bu, 2u);
    sor1_w16(made + 0x24u, 0xFFFDu);
}

/* @inside $005B16: the part before the car goes with it. */
static void car_part_with(uint32_t object) { sor1_w16(object + 0x10u, sor1_r16(sor1_r16(object + 0x50u) + 0x10u)); }

/* @inside $005B22 */
static void shell_rise(uint32_t object) {
    sor1_move(object);
    if (sor1_r16(object + 0x60u) < sor1_r16(object + 0x18u)) return;
    next_state(object);
    sor1_w16(object + 0x52u, 0x0Cu);
    sor1_w16(0xFFFA44u, 0u);
}

/* @inside $005B40 */
static void shell_burst(uint32_t object) {
    if (!count16(object + 0x52u)) return;
    next_state(object);
    bits_set(object, 4u);
    uint32_t made;
    (void)sor1_free_d100(&made);
    made_at(made, 5u, object);
    bits_set(made, 4u);
    sor1_w16(made + 0x52u, 6u);
    sor1_w16(made + 0x54u, 0x3Cu);
    sor1_w8(made + 0x0Bu, 3u);
    sor1_sound_queue(sor1_r8(0xFFFA1Cu) != 0u ? 0xCDu : 0xA9u);
}

/* @inside $005B94 */
static void shell_frame_2(uint32_t object) {
    if (sor1_r8(object + 0x0Au) >= 2u) bits_clear(object, 4u);
}

/* @inside $005BA4: one more after +$52 frames; it ends at its fourth frame. */
static void blast_send(uint32_t object) {
    if (count16(object + 0x52u)) {
        uint32_t made;
        (void)sor1_free_d100(&made);
        made_at(made, 5u, object);
        bits_set(made, 4u);
        sor1_w8(made + 0x0Bu, 4u);
        sor1_w16(made + 0x52u, 0x40u);
    }
    if (sor1_r8(object + 0x0Au) >= 3u) sor1_object_clear_5be2(object);
}

/* @inside $005BF8: the end, which moves the front plane on 4 scroll states ($FFE000), or in stage 7 the
 * back plane 1 ($FFE100). */
static void blast_end(uint32_t object) {
    if (sor1_r16(0xFFFF02u) == 6u) add16(0xFFE100u, 1u);
    else add16(0xFFE000u, 4u);
    sor1_object_end(object);
}

/* @inside $005BEC */
static void blast_last(uint32_t object) {
    if (sor1_r8(object + 0x0Au) < 3u) return;
    sor1_object_clear_5be2(object);
    blast_end(object);
}

/* @inside $005C0E */
static void blast_wait(uint32_t object) {
    if (!count16(object + 0x54u)) return;
    bits_set(object, 1u);
    blast_end(object);
}

/* @routine $00597C
 * A type 5: the police car of a special attack, and by +$B its part in front, the shell it
 * sends up, and that one's blasts. */
void sor1_police_car(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: car_start(object); break;
    case 1u: car_drive(object); break;
    case 2u: car_brake(object); break;
    case 3u: car_shell_send(object); break;
    case 5u: car_part_with(object); break;
    case 6u: shell_rise(object); break;
    case 7u: shell_burst(object); break;
    case 8u: shell_frame_2(object); break;
    case 9u: blast_send(object); break;
    case 10u: blast_last(object); break;
    case 11u: blast_wait(object); break;
    case 12u: blast_end(object); break;
    default: break;
    }
}

/* @inside $006416 */
static void rocket_start(uint32_t object) {
    sor1_w8(object + STATE, 2u);
    if (sor1_r8(object + 0x0Bu) == 0u) {
        sor1_w8(object + STATE, 0u);
        bits_set(object, 1u);
        sor1_sound_queue(0xACu);
    }
    sor1_stage_flags(object);
    sor1_w16(object + 0x50u, 0x28u);
    sor1_state_next_0(object, 0x01E2B2u, 0u);
}

/* @inside $006448: a rocket every second frame, $30 in all, at the places of the table at $0064B2:
 * across the screen, and in depth. */
static void rocket_send(uint32_t object) {
    if (!count16(object + 0x50u)) return;
    sor1_w16(object + 0x50u, 2u);
    uint32_t made;
    if (!sor1_free_d100(&made)) return;
    const uint8_t *from = sor1_data(0x0064B2u + (sor1_r16(object + 0x52u) & 0x0Fu) * 4u, 4u);
    sor1_w8(made, 0x0Du);
    bits_set(made, 4u);
    sor1_w8(made + 0x0Bu, 1u);
    sor1_w16(made + 0x1Cu, 8u);
    sor1_w16(made + 0x24u, 0x0Eu);
    sor1_w16(made + 0x10u, (uint16_t)(sor1_be16(from) + sor1_r16(0xFFE002u) - 0x30u));
    sor1_w16(made + 0x14u, sor1_be16(from + 2));
    add16(object + 0x52u, 1u);
    if (sor1_r16(object + 0x52u) < 0x30u) return;
    sor1_w8(object + STATE, 5u);
    sor1_w16(object + 0x50u, 0x38u);
}

/* @inside $0064F2 */
static void rocket_fall(uint32_t object) {
    uint16_t height;
    add32(object + 0x24u, 0x8880u);
    sor1_move(object);
    if (sor1_ground_here(object, &height) == 0u || height == 0u) return;
    const uint8_t hit = sor1_r8(0xFFFA51u);
    sor1_w8(0xFFFA51u, hit | 1u);
    if ((hit & 1u) == 0u) {
        sor1_w8(0xFFFA44u, 1u);
        sor1_w8(0xFFFA45u, 0x74u);
    }
    sor1_w8(0xFFFA41u, 1u);
    next_state(object);
    sor1_animation_start(object, sor1_r32(object + 4u), 4u);
}

/* @inside $006532 */
static void rocket_burst(uint32_t object) {
    if (sor1_r8(object + 0x0Au) == 7u) sor1_object_clear_5be2(object);
}

/* @inside $00653E */
static void special_end(uint32_t object) {
    if (!count16(object + 0x50u)) return;
    sor1_w8(0xFFFA1Au, 0u);
    sor1_object_clear_5be2(object);
}

/* @routine $0063F6
 * A type $D: a special attack's rockets (+$B set) and what sends them. */
void sor1_rockets(uint32_t object) {
    with_camera(object);
    switch (sor1_r8(object + STATE)) {
    case 0u: rocket_start(object); break;
    case 1u: rocket_send(object); break;
    case 2u: sor1_object_clear_5be2(object); break;
    case 3u: rocket_fall(object); break;
    case 4u: rocket_burst(object); break;
    case 5u: special_end(object); break;
    default: break;
    }
}

/* @inside $00656E */
static void napalm_start(uint32_t object) {
    sor1_stage_flags(object);
    bits_set(object, 4u);
    sor1_w16(object + 0x50u, 0x28u);
    if (sor1_r8(object + 0x0Bu) != 0u) {
        sor1_w16(object + 0x50u, 2u);
        sor1_w8(object + STATE, 3u);
        sor1_animation_set(object, 0x01E78Cu, 4u, 6u);
        return;
    }
    bits_set(object, 1u);
    add16(object + 0x10u, 0x80u);
    sor1_w16(object + 0x14u, 0x60u);
    sor1_w16(object + 0x18u, 0u);
    sor1_state_next_0(object, 0x01E78Cu, 6u);
    sor1_sound_queue(0xAAu);
}

/* @inside $0065BE */
static void napalm_wait(uint32_t object) {
    if (!count16(object + 0x50u)) return;
    bits_clear(object, 1u);
    next_state(object);
    sor1_w16(object + 0x24u, 0x10u);
    sor1_w16(object + 0x1Cu, 3u);
}

/* @inside $0065DC */
static void napalm_fall(uint32_t object) {
    uint16_t height;
    sor1_move(object);
    if (sor1_ground_here(object, &height) != 0u) {
        sor1_w16(object + 0x18u, height);
        next_state(object);
        sor1_w16(object + 0x50u, 3u);
        sor1_animation_start(object, sor1_r32(object + 4u), (uint16_t)(sor1_r16(object + 8u) + 4u));
        return;
    }
    if (sor1_r16(0xFFFF02u) == 3u && height == 0x1000u) sor1_w16(object + 0x14u, 0x40u);
}

/* @inside $006618: the first fire makes one on each side, those one more on their own side. */
static void napalm_spread(uint32_t object) {
    if (!count16(object + 0x50u)) return;
    const uint8_t hit = sor1_r8(0xFFFA51u);
    sor1_w8(0xFFFA51u, hit | 2u);
    if ((hit & 2u) == 0u) sor1_sound_queue(0xADu);
    next_state(object);
    sor1_w16(object + 0x52u, 0x0201u);
    sor1_w16(object + 0x54u, 0u);
    if (sor1_r16(object + 0x56u) >= 0x0Fu) return;
    const uint8_t side = sor1_r8(object + 0x0Bu);
    if (side != 0u) {
        sor1_side_object(object, side);
        return;
    }
    sor1_side_object(object, 1u);
    sor1_side_object(object, 0xFFu);
}

/* @inside $0066C4: the shapes (+9) of the table at $006720. */
static void napalm_burn(uint32_t object) {
    if (!count8(object + 0x53u)) return;
    sor1_w8(object + 0x53u, sor1_r8(object + 0x52u));
    const uint8_t shape = sor1_data(0x006720u + sor1_r16(object + 0x54u), 1u)[0];
    sor1_w8(object + 9u, shape);
    if ((shape & 0x80u) == 0u) {
        if (sor1_r16(object + 8u) == 0x0Cu) { /* the shape is its low byte */
            sor1_w16(0xFFFB40u, (uint16_t)(sor1_r16(object + 0x14u) - 0x0Cu));
            if (sor1_r16(object + 0x56u) == 0x0Bu) sor1_w8(0xFFFA41u, 1u);
        }
        add16(object + 0x54u, 1u);
        return;
    }
    if (sor1_r16(object + 0x56u) < 0x0Fu) {
        sor1_object_clear_5be2(object);
        return;
    }
    bits_set(object, 1u);
    sor1_w16(object + 0x50u, 0x18u);
    next_state(object);
}

/* @routine $00654E
 * A type $E: a special attack's shell that falls and burns outward on both sides, $F pieces on
 * each. */
void sor1_napalm(uint32_t object) {
    with_camera(object);
    switch (sor1_r8(object + STATE)) {
    case 0u: napalm_start(object); break;
    case 1u: napalm_wait(object); break;
    case 2u: napalm_fall(object); break;
    case 3u: napalm_spread(object); break;
    case 4u: napalm_burn(object); break;
    case 5u: special_end(object); break;
    default: break;
    }
}

/* A block of two cells by two to `to`, its lower row `row` + 4 bytes after its upper. */
static uint32_t block(uint32_t to, uint8_t number, uint16_t row) {
    const uint8_t *cells = sor1_data(sor1_r32(0xFFE032u) + number * 8u, 8u);
    sor1_w32(to, sor1_be32(cells));
    sor1_w32(to + 4u + row, sor1_be32(cells + 4));
    return to + 4u;
}

/* @inside $00766E */
static void window_start(uint32_t object) { sor1_state_next_shown(object, 0x06EDBCu); }

/* @inside $007678: as many of sixteen pieces as there are free
 * objects of the eight at $FFC900, by the records at $00773E (their two speeds, frame and column),
 * and the blocks at $007724, seven rows of three, for the plane. */
static void window_break(uint32_t object) {
    sor1_sound_queue(0xC2u);
    sor1_w8(0xFFFA0Du, 1u);
    const uint16_t x = (uint16_t)(sor1_r16(object + 0x10u) - 0x10u), z = (uint16_t)(sor1_r16(object + 0x14u) - 4u);
    uint16_t y = sor1_r16(object + 0x18u);
    uint32_t made;
    for (uint32_t i = 0; sor1_free_c900(&made); i++) {
        const uint8_t *from = sor1_data(0x00773Eu + i * 6u, 6u);
        y = (uint16_t)(y - 4u);
        sor1_w8(made, 0x44u);
        sor1_w16(made + 0x10u, (uint16_t)(x + sor1_data(0x00773Au + from[5], 1u)[0]));
        sor1_w16(made + 0x14u, z);
        sor1_w16(made + 0x18u, y);
        sor1_w32(made + 0x1Cu, (uint32_t)(int32_t)(int16_t)sor1_be16(from) << 8);
        sor1_w32(made + 0x24u, (uint32_t)(int32_t)(int16_t)sor1_be16(from + 2) << 8);
        sor1_w8(made + 0x0Bu, from[4]);
    }
    uint32_t to = VRAM_BUFFER;
    sor1_w32(to, 0x45000003u);
    sor1_w16(to + 4u, 5u);
    sor1_w16(to + 6u, 0x0Du);
    to += 8u;
    for (uint32_t i = 0; i < 21u; i++) {
        to = block(to, sor1_data(0x007724u + i, 1u)[0], 8u);
        if (i % 3u == 2u) to += 12u;
    }
    sor1_w8(0xFFFA18u, 1u);
    sor1_container_end(object);
}

/* @routine $007662
 * A window that breaks. */
void sor1_window(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: window_start(object); break;
    case 1u: window_break(object); break;
    default: break;
    }
}

/* @inside $0077FC: by the players in the game ($FFFF18) one of the three records at $0077C2: the
 * VDP address, the cells of a row, the rows and the blocks of a row (one less each), where in the text at
 * $0078A2 they start, and the bytes from the end of a block's upper row to its lower. */
static void wall_break(uint32_t object) {
    uint32_t at = 0xFFA000u;
    for (uint32_t i = 0; i < 48u; i++) at = sor1_fill128(at, 0u);
    const uint8_t players = sor1_r8(0xFFFF18u);
    const uint8_t *from = sor1_data(0x0077B4u + players * 14u, 14u);
    sor1_w32(VRAM_BUFFER, sor1_be32(from));
    sor1_w32(VRAM_BUFFER + 4u, sor1_be32(from + 4));
    const uint32_t text = 0x0078A2u + sor1_be16(from + 10), blocks = sor1_r32(0xFFE032u);
    const uint16_t row = sor1_be16(from + 12);
    uint32_t to = VRAM_BUFFER + 8u;
    for (uint32_t i = 0; i <= sor1_be16(from + 8); i++) to = block(to, sor1_data(text + i, 1u)[0], row);
    const uint32_t wide = players == 3u ? 3u : 1u;
    for (uint32_t line = 0; line < 2u; line++) {
        to += row + 4u;
        for (uint32_t i = 0; i < wide; i++) to = sor1_block_four(blocks, line == 0u ? 0xB7u : 0x4Bu, to, row);
    }
    sor1_w8(0xFFFA18u, 1u);
    sor1_container_end(object);
}

/* @inside $0077EC: the original also gives it an animation, which its end then clears. */
static void wall_start(uint32_t object) {
    sor1_sound_queue(0xC2u);
    wall_break(object);
}

/* @routine $0077B6
 * A wall that breaks at once. */
void sor1_wall(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: wall_start(object); break;
    case 1u: wall_break(object); break;
    default: break;
    }
}

/* @inside $007A8E */
static void press_start(uint32_t object) {
    sor1_w16(object + 0x18u, 0x40u);
    sor1_w8(object + 0x34u, 0x14u);
    sor1_state_next_shown(object, 0x06E4A0u);
}

/* @inside $007AA4: until a player is from $30 to the left to $60 to the right. */
static void press_wait(uint32_t object) {
    const uint16_t left = (uint16_t)(sor1_r16(object + 0x10u) - 0x30u), right = (uint16_t)(left + 0x90u);
    for (uint32_t player = 0xFFB800u; player <= 0xFFB880u; player += 0x80u) {
        const uint16_t x = sor1_r16(player + 0x10u);
        if (left < x && right >= x) {
            next_state(object);
            sor1_w8(object + 0x57u, 0x0Bu);
            return;
        }
    }
}

/* @inside $007ADE: a light blinks: two cells for the plane at the place of the table at $007B28. */
static void press_blink(uint32_t object) {
    if (!count8(object + 0x57u)) {
        const uint8_t on = sor1_r8(object + 0x56u);
        sor1_w32(VRAM_BUFFER, sor1_be32(sor1_data(0x007B28u + sor1_r8(object + 0x40u) * 4u, 4u)));
        sor1_w32(VRAM_BUFFER + 4u, 0x00010000u);
        sor1_w8(object + 0x56u, on ^ 1u);
        sor1_w32(VRAM_BUFFER + 8u, (on & 1u) != 0u ? 0x60046005u : 0x009C009Du);
        sor1_w8(0xFFFA18u, 1u);
        return;
    }
    next_state(object);
    sor1_w16(object + 0x24u, 2u);
    sor1_w16(object + 0x54u, 0u);
    sor1_list_join(object);
}

/* @inside $007B48: down, with two touches a frame and a part made as it passes each of the first
 * four heights in the table at $007BC4; it stops above the fifth. */
static void press_down(uint32_t object) {
    sor1_w8(object + 2u, 0xF4u);
    sor1_touch_mark(object);
    sor1_w8(object + 2u, 0xEAu);
    sor1_touch_mark(object);
    sor1_w8(object + 2u, 0xE9u);
    add32(object + 0x24u, 0x8000u);
    sor1_move(object);
    if (sor1_be16(sor1_data(0x007BC4u + sor1_r16(object + 0x54u), 2u)) < sor1_r16(object + 0x18u)) {
        uint32_t made;
        add16(object + 0x54u, 2u);
        if (sor1_free_d080(&made)) {
            made_at(made, 0x43u, object);
            sor1_w16(made + 0x50u, (uint16_t)object);
        }
    }
    if (sor1_r16(object + 0x18u) < 0xA0u) return;
    sor1_w32(object + 0x24u, 0xFFFD0000u);
    sor1_w8(object + 0x52u, 0u);
    next_state(object);
    sor1_shake_start();
    sor1_list_leave(object);
}

/* @inside $007BFA: it bounces four times, with sound $C6 at the first. */
static void press_bounce(uint32_t object) {
    add32(object + 0x24u, 0x4000u);
    sor1_move(object);
    if (sor1_r16(object + 0x18u) < 0xA0u) return;
    if (sor1_r8(object + 0x52u) == 0u) sor1_sound_queue(0xC6u);
    sor1_w32(object + 0x24u, 0u - sor1_r32(object + 0x24u));
    sor1_w8(object + 0x52u, sor1_r8(object + 0x52u) + 1u);
    if (sor1_r8(object + 0x52u) < 4u) return;
    sor1_w8(object + 0x50u, 0x32u);
    next_state(object);
}

/* @inside $007C36 */
static void press_rest(uint32_t object) {
    if (!count8(object + 0x50u)) return;
    sor1_w32(object + 0x24u, 0xFFFE0000u);
    next_state(object);
}

/* @inside $007C4A */
static void press_up(uint32_t object) {
    sor1_move(object);
    if (sor1_r16(object + 0x18u) >= 0x40u) return;
    next_state(object);
    sor1_w8(object + 0x50u, 0x32u);
    sor1_w16(object + 0x18u, 0x40u);
}

/* @inside $007C68 */
static void press_again(uint32_t object) { sor1_w8(object + STATE, 1u); }

/* @routine $007A6C
 * The press: a player under it starts a light that blinks; it comes down, bounces, rests and goes
 * back up. A special attack ($FFFA1A) stops it. */
void sor1_press(uint32_t object) {
    if (sor1_r16(0xFFFA1Au) != 0u) return;
    switch (sor1_r8(object + STATE)) {
    case 0u: press_start(object); break;
    case 1u: press_wait(object); break;
    case 2u: press_blink(object); break;
    case 3u: press_down(object); break;
    case 4u: press_bounce(object); break;
    case 5u: press_rest(object); break;
    case 6u: press_up(object); break;
    case 7u: press_rest(object); break;
    case 8u: press_again(object); break;
    default: break;
    }
}
