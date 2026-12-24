/* Batch 62: containers (what a hit does to them, what comes out: +$41, $007E54), their
 * pieces, and the clearing of the VDP and of its tables. In all, sor1_touch() or sor1_touch_side()
 * says how it was touched: 5 and 2 are hits, 3 a hit that does nothing to a container (the other's note
 * of it is taken back). */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004, Z80_BUS = 0xA11100 };
enum { STATE = 0x30, SOLID = 0x3A };

static void bits_set(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void solid_set(uint32_t object) { sor1_w8(object + SOLID, sor1_r8(object + SOLID) | 1u); }
static void solid_clear(uint32_t object) { sor1_w8(object + SOLID, sor1_r8(object + SOLID) & 0xFEu); }
static void add16(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }
static void add32(uint32_t at, uint32_t add) { sor1_w32(at, sor1_r32(at) + add); }
static uint16_t word_at(uint32_t table, uint16_t offset) { return sor1_be16(sor1_data(table + offset, 2u)); }

/* On the street ($A0 high) and solid. */
static void stand(uint32_t object) {
    solid_set(object);
    sor1_w16(object + 0x18u, 0xA0u);
}

/* Take back the note of a touch in the other object. */
static void touch_forget(uint32_t object) {
    const uint32_t other = sor1_r16(object + 0x3Eu);
    sor1_w16(other + 0x7Eu, 0u);
    sor1_w8(other + 0x7Cu, 0u);
}

/* What a container's hit is: true for one that breaks it. */
static bool hit(uint32_t object, uint8_t touch) {
    if (touch == 3u) touch_forget(object);
    return touch == 5u || touch == 2u;
}

/* The object is in state 2, with the animation at `offset` in its table (+9). */
static void animation_kept(uint32_t object, uint8_t offset) {
    sor1_w8(object + 9u, offset);
    sor1_w8(object + STATE, 2u);
}

/* @routine $006B0A
 * Start a container ($006B34), or, with +$31 set, one of its pieces: the animation at that offset, state 2. */
void sor1_crate_start(uint32_t object) {
    sor1_state_next_shown(object, 0x06CCE8u);
    const uint8_t piece = sor1_r8(object + 0x31u);
    if (piece == 0u) {
        stand(object);
    } else {
        animation_kept(object, piece);
    }
}

/* Break a container to pieces: `count` of the ten-byte records at `records` (X and height
 * speeds, a number, and the index of an X distance in the table at `across`), from the place
 * (x, z), each 8 higher than the one before. `type` and its number go to the piece at +0
 * and `number_at`. True when all are made. */
static bool pieces_make(uint32_t object, bool (*free_object)(uint32_t *), uint32_t count, uint32_t records, uint32_t across,
                        uint16_t x, uint16_t z, uint32_t number_at, uint8_t type) {
    uint16_t y = sor1_r16(object + 0x18u);
    uint32_t made;
    for (; count != 0u && free_object(&made); count--, records += 10u) {
        const uint8_t *record = sor1_data(records, 10u);
        y = (uint16_t)(y - 8u);
        sor1_w8(made, type);
        sor1_w16(made + 0x10u, (uint16_t)(x + sor1_data(across + record[9], 1u)[0]));
        sor1_w16(made + 0x14u, z);
        sor1_w16(made + 0x18u, y);
        sor1_w32(made + 0x1Cu, sor1_be32(record));
        sor1_w32(made + 0x24u, sor1_be32(record + 4));
        sor1_w8(made + number_at, record[8]);
        if (type == 0x11u) {
            sor1_w8(made + 1u, 0x10u);
        } else {
            bits_set(made, 4u);
        }
    }
    return count == 0u;
}

/* $006BC2: the touch is taken back, but not for an object of type 9. */
static void crate_forget(uint32_t object) {
    if (sor1_r8(sor1_r16(object + 0x3Eu)) != 9u) touch_forget(object);
}

/* @routine $006B34
 * That container: a hit lets out what it holds, animates it for ten frames (state 3), then 8 (state 4), and makes
 * pieces of type $11, as many of ten as there are free objects of the eight at $FFCD00. */
void sor1_crate(uint32_t object) {
    const uint8_t touch = sor1_touch(object);
    if (touch == 3u) crate_forget(object);
    if (touch != 5u && touch != 2u) return;
    solid_clear(object);
    sor1_sound_queue(0xC0u);
    sor1_drop_held(object);
    sor1_w8(object + 0x47u, 0x0Au);
    sor1_w8(object + STATE, 3u);
    bits_set(object, 4u);
    if (!pieces_make(object, sor1_free_cd00, 10u, 0x006BD8u, 0x006BD4u, (uint16_t)(sor1_r16(object + 0x10u) - 12u),
                     (uint16_t)(sor1_r16(object + 0x14u) + 4u), 0x31u, 0x11u)) {
        crate_forget(object); /* always: there are eight objects for the ten */
    }
}

/* @routine $006C3C
 * A piece that falls until it is on the ground, then ends. */
void sor1_piece_falls(uint32_t object) {
    uint16_t height;
    sor1_move(object);
    if (sor1_ground_here(object, &height) != 0u) {
        sor1_container_end(object);
    } else {
        add32(object + 0x24u, 0xF000u);
    }
}

/* @routine $006C66
 * Count +$47 down; at 0 the object ends. */
void sor1_count_47_end(uint32_t object) {
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x47u) - 1u);
    sor1_w8(object + 0x47u, left);
    if (left == 0u) sor1_container_end(object);
}

/* @routine $007A62
 * The same code again. */
void sor1_count_47_end_7a62(uint32_t object) { sor1_count_47_end(object); }

/* @routine $006C96
 * Start the container of $006CAC. */
void sor1_box_start_6c96(uint32_t object) {
    stand(object);
    sor1_state_next_shown(object, 0x06D25Eu);
}

/* A hit container that flies off: it lets out what it holds, goes to the hit's side at the
 * speed the table `speeds` has for it, `up` pixels a frame up, with animation `offset`,
 * in state 2. */
static void knocked(uint32_t object, uint32_t speeds, uint16_t side, uint16_t offset, uint16_t up) {
    solid_clear(object);
    sor1_drop_held(object);
    sor1_w16(object + 0x1Cu, word_at(speeds, side));
    sor1_animation_start(object, sor1_r32(object + 4u), offset);
    sor1_w16(object + 0x24u, up);
    sor1_w8(object + STATE, 2u);
}

/* The same for $18 frames (+$47), with sound $C1. */
static void knocked_18(uint32_t object, uint32_t speeds, uint16_t side, uint16_t offset, uint16_t up) {
    knocked(object, speeds, side, offset, up);
    sor1_w8(object + 0x47u, 0x18u);
    bits_set(object, 4u);
    sor1_sound_queue(0xC1u);
}

/* @routine $006CAC
 * A container that a hit throws up 9 pixels a frame and 4 to the side, with the animation of
 * that side. */
void sor1_box_6cac(uint32_t object) {
    uint16_t side = 0u;
    if (hit(object, sor1_touch_side(object, &side))) knocked_18(object, 0x006D0Au, side, (uint16_t)(side + 2u), 0xFFF7u);
}

/* @routine $006D0E
 * It flies, for +$47 frames, and goes up 4 pixels a frame again when it is on the ground. */
void sor1_box_flies(uint32_t object) {
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x47u) - 1u);
    sor1_w8(object + 0x47u, left);
    if (left == 0u) {
        sor1_container_end(object);
        return;
    }
    uint16_t height;
    add32(object + 0x24u, (sor1_r8(object + 0x24u) & 0x80u) != 0u ? 0xE800u : 0x18000u);
    sor1_move(object);
    if (sor1_ground_here(object, &height) != 0u) sor1_w32(object + 0x24u, 0xFFFC0000u);
}

/* @routine $0070D6
 * Start the container of $007142, or, with +$B set, one of its pieces (state 2, with the
 * second animation). */
void sor1_box_start_70d6(uint32_t object) {
    bits_set(object, 0x40u);
    if (sor1_r8(object + 0x0Bu) != 0u) {
        sor1_w8(object + STATE, 1u);
        sor1_state_next_2(object, 0x06D628u, 0u);
        return;
    }
    stand(object);
    sor1_state_next_0(object, 0x06D628u, 0u);
}

/* The end of a step in the air: on the ground it goes up again at half its speed, with sound
 * $C4, and the second time it ends. */
static void bounce_or_end(uint32_t object) {
    uint16_t height;
    if (sor1_ground_here(object, &height) == 0u) return;
    sor1_w16(object + 0x18u, height);
    bits_set(object, 4u);
    const uint8_t count = (uint8_t)(sor1_r8(object + 0x50u) + 1u);
    sor1_w8(object + 0x50u, count);
    if (count >= 2u) {
        sor1_container_end(object);
        return;
    }
    sor1_w32(object + 0x24u, (uint32_t)((int32_t)(0u - sor1_r32(object + 0x24u)) >> 1));
    sor1_sound_queue(0xC4u);
}

/* @routine $007104
 * A thing in the air that bounces once (+$50 counts) and ends. */
void sor1_box_bounces(uint32_t object) {
    add32(object + 0x24u, 0x8800u);
    sor1_move(object);
    bounce_or_end(object);
}

/* @routine $0075EE
 * The same, but pulled down by $0.E8 a frame on its way up and $0.68 on its way down. */
void sor1_box_bounces_75ee(uint32_t object) {
    add32(object + 0x24u, (sor1_r8(object + 0x24u) & 0x80u) != 0u ? 0xE800u : 0x6800u);
    sor1_move(object);
    bounce_or_end(object);
}

/* @routine $007142
 * A container that a hit breaks into four pieces of type $18, from 36 above it down by
 * 12, by the speeds at $0071D4 (height) and $0071C4 (X, by side). It ends. */
void sor1_box_7142(uint32_t object) {
    uint16_t side = 0u;
    if (!hit(object, sor1_touch_side(object, &side))) return;
    solid_clear(object);
    sor1_sound_queue(0xC4u);
    sor1_drop_held(object);
    uint16_t y = (uint16_t)(sor1_r16(object + 0x18u) - 0x24u), row = 6u;
    uint32_t made;
    for (uint32_t i = 0; i < 4u && sor1_free_cd00(&made); i++, row = (uint16_t)(row - 2u), y = (uint16_t)(y + 12u)) {
        sor1_w8(made, 0x18u);
        sor1_w8(made + 0x0Bu, 1u);
        sor1_place_copy(object, made);
        sor1_w16(made + 0x18u, y);
        sor1_w16(made + 0x24u, word_at(0x0071D4u, row));
        sor1_w16(made + 0x1Cu, word_at(0x0071C4u, (uint16_t)(row * 2u + side)));
    }
    sor1_container_end(object);
}

/* @routine $007238
 * Start an object in the state after its own plus +$40. */
void sor1_object_start_7238(uint32_t object) {
    sor1_w16(object + 0x18u, 0xA0u);
    sor1_w8(object + STATE, (uint8_t)(sor1_r8(object + STATE) + sor1_r8(object + 0x40u)));
    sor1_state_next_shown(object, 0x06D5D2u);
}

/* @routine $007382
 * Start a container of $007392. */
void sor1_box_start_7382(uint32_t object) {
    sor1_w16(object + 0x18u, 0xA0u);
    sor1_state_next_shown(object, 0x06DB60u);
}

/* @routine $00745A
 * Another. */
void sor1_box_start_745a(uint32_t object) {
    sor1_w16(object + 0x18u, 0xA0u);
    sor1_state_next_shown(object, 0x06DB94u);
}

/* @routine $007392
 * A container that a hit throws 5 pixels a frame to its side and 6 up (state 2). A type $45
 * goes 10 up, and with +$40 set it hurts as well: sor1_hit_45(), and a player that
 * touches it so (3) is marked. The sound is $B7 for type $1C, $C2 for $45, else $C5. */
void sor1_box_7392(uint32_t object) {
    uint16_t side = 0u;
    const uint8_t touch = sor1_touch_side(object, &side);
    if (touch == 0u) return;
    const uint8_t type = sor1_r8(object);
    const uint32_t other = sor1_r16(object + 0x3Eu);
    if (type == 0x45u && sor1_r8(object + 0x40u) != 0u) {
        if (touch == 3u) {
            sor1_w8(other + 0x7Cu, 1u); /* sor1_hit_45() sets +$7D */
        }
        solid_clear(object);
        sor1_hit_45(object, other);
    } else if (touch == 1u) {
        sor1_hit_45(object, other);
        return;
    } else if (!hit(object, touch)) {
        return;
    }
    sor1_drop_held(object);
    sor1_w16(object + 0x24u, type == 0x45u ? 0xFFF6u : 0xFFFAu);
    sor1_sound_queue(type == 0x1Cu ? 0xB7u : type == 0x45u ? 0xC2u : 0xC5u);
    sor1_w16(object + 0x1Cu, word_at(0x007444u, side));
    sor1_w8(object + STATE, 2u);
    sor1_animation_start(object, sor1_r32(object + 4u), (uint16_t)(type == 0x45u ? 2u : side + 2u));
}

/* @routine $0075E6
 * One that moves by itself first. */
void sor1_box_moves(uint32_t object) {
    sor1_move(object);
    sor1_box_7392(object);
}

/* @routine $00747C
 * Start the container of $0074A6, or, with +$B set, its piece: the animation at that offset, state 2. */
void sor1_box_start_747c(uint32_t object) {
    sor1_state_next_shown(object, 0x06DBC8u);
    const uint8_t piece = sor1_r8(object + 0x0Bu);
    if (piece == 0u) {
        stand(object);
    } else {
        animation_kept(object, piece);
    }
}

/* @routine $0074A6
 * A container that a hit throws 4 pixels a frame to its side and 4 up (state 2), and that
 * sends a piece of type $1D, 32 higher, 5 to the side and 6 up. */
void sor1_box_74a6(uint32_t object) {
    uint16_t side = 0u;
    if (!hit(object, sor1_touch_side(object, &side))) return;
    sor1_sound_queue(0xC1u);
    knocked(object, 0x00752Cu, side, 2u, 0xFFFCu);
    uint32_t made;
    if (!sor1_free_cd00(&made)) return;
    sor1_w8(made, 0x1Du);
    sor1_place_copy(object, made);
    add16(made + 0x18u, 0xFFE0u);
    sor1_w16(made + 0x24u, 0xFFFAu);
    sor1_w16(made + 0x1Cu, word_at(0x007530u, side));
    sor1_w8(made + 0x0Bu, 4u);
}

/* @routine $007CCE
 * Start the container of $007CEA. */
void sor1_box_start_7cce(uint32_t object) {
    bits_set(object, 0x10u);
    stand(object);
    sor1_state_next_shown(object, 0x06DEBEu);
}

/* @routine $007CEA
 * As $006CAC, but 6 pixels to the side and 7 up, with animation 2 for both sides. */
void sor1_box_7cea(uint32_t object) {
    uint16_t side = 0u;
    if (hit(object, sor1_touch_side(object, &side))) knocked_18(object, 0x007D46u, side, 2u, 0xFFF9u);
}

/* @routine $00792E
 * Start the container of $00795A, or, with +$B set, one of its pieces: animation 2, state 3. */
void sor1_box_start_792e(uint32_t object) {
    sor1_state_next_shown(object, 0x06E46Cu);
    if (sor1_r8(object + 0x0Bu) == 0u) {
        stand(object);
    } else {
        sor1_w16(object + 8u, 2u);
        sor1_w8(object + STATE, 3u);
    }
}

/* @routine $00795A
 * A container that a hit breaks (state 2, for $14 frames) into eight pieces of type $41. */
void sor1_box_795a(uint32_t object) {
    if (!hit(object, sor1_touch(object))) return;
    solid_clear(object);
    sor1_sound_queue(0xC2u);
    sor1_drop_held(object);
    sor1_w8(object + 0x47u, 0x14u);
    bits_set(object, 4u);
    sor1_w8(object + STATE, 2u);
    if (!pieces_make(object, sor1_free_d100, 8u, 0x0079FEu, 0x0079FAu, (uint16_t)(sor1_r16(object + 0x10u) - 16u),
                     (uint16_t)(sor1_r16(object + 0x14u) + 8u), 0x0Bu, 0x41u)) {
        touch_forget(object);
    }
}

/* @routine $007BCE
 * A hit on a thing that stands it: 3 is taken back, and 1 marks the other (+$7D). */
void sor1_touch_mark(uint32_t object) {
    const uint8_t touch = sor1_touch(object);
    if (touch == 3u) touch_forget(object);
    if (touch == 1u) sor1_w8(sor1_r16(object + 0x3Eu) + 0x7Du, 1u);
}

/* @routine $007546
 * Start a type $45 container, hidden until its X is over the camera's less 32, or, with +$40 of
 * 3 and more, over the camera's plus $160. With +$40 set, it comes with sound $CB, 3 in
 * +$34 and the speed that the table at $0075DC has, at the depth of a player in play: each
 * in turn (bit 0 of $FFFA17). One that moves goes on the list at $FFFB24. */
void sor1_barrel_start(uint32_t object) {
    const uint16_t camera = sor1_r16(0xFFE002u), x = sor1_r16(object + 0x10u);
    const uint8_t kind = sor1_r8(object + 0x40u);
    bits_set(object, 1u);
    if ((uint16_t)(kind >= 3u ? camera + 0x160u : camera - 0x20u) >= x) return;
    sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFEu);
    if (kind != 0u) {
        sor1_w8(object + 0x34u, 3u);
        sor1_sound_queue(0xCBu);
        sor1_w16(object + 0x1Cu, word_at(0x0075DCu, (uint16_t)(kind * 2u)));
        const uint8_t turn = sor1_r8(0xFFFA17u);
        sor1_w8(0xFFFA17u, turn ^ 1u);
        uint32_t player = (turn & 1u) != 0u ? 0xFFB880u : 0xFFB800u;
        if (sor1_r8(player) == 0u) player ^= 0x80u;
        sor1_w16(object + 0x14u, sor1_r16(player + 0x14u));
    }
    solid_set(object);
    sor1_w16(object + 0x18u, 0xA8u);
    sor1_state_next_shown(object, 0x06ED72u);
    if (sor1_r16(object + 0x1Cu) != 0u) sor1_list_join(object);
}

/* @routine $00761C
 * Start an object at height $80: with +$40 set, by its second animation, and bit 7 of +1. */
void sor1_object_start_761c(uint32_t object) {
    sor1_w16(object + 0x18u, 0x80u);
    if (sor1_r8(object + 0x40u) == 0u) {
        sor1_state_next_shown(object, 0x06EDC2u);
        return;
    }
    bits_set(object, 0xC0u);
    sor1_state_next_2(object, 0x06EDC2u, 0u);
}

/* @routine $008046
 * Fill 128 bytes. Returns the address after them. */
uint32_t sor1_fill128_8046(uint32_t dst, uint32_t value) { return sor1_fill128(dst, value); }

/* @routine $00804C
 * Clear the camera's data, $FFE000-$FFE1FF. */
void sor1_planes_data_clear(void) {
    for (uint32_t at = 0xFFE000u; at < 0xFFE200u;) at = sor1_fill128_8046(at, 0u);
}

/* @routine $00805A
 * Clear the palettes, $FFF400-$FFF4FF. */
void sor1_palettes_clear(void) {
    for (uint32_t at = 0xFFF400u; at < 0xFFF500u;) at = sor1_fill128_8046(at, 0u);
}

/* @routine $007FB8
 * Set the VDP's registers and clear all: VRAM by a DMA fill, the tables in work RAM, the
 * palettes by a DMA of them, and 64 bytes of VSRAM. The Z80's bus is held during each DMA. */
void sor1_vdp_clear(void) {
    sor1_vdp_registers();
    sor1_dev_write(Z80_BUS, 0x0100u, 2u);
    sor1_dev_write(VDP_CTRL, 0x8F01u, 2u);
    sor1_dev_write(VDP_CTRL, 0x93FF94FFu, 4u);
    sor1_dev_write(VDP_CTRL, 0x9780u, 2u);
    sor1_dev_write(VDP_CTRL, 0x40000080u, 4u);
    sor1_dev_write(VDP_DATA, 0u, 2u);
    while ((sor1_dev_read(VDP_CTRL, 2u) & 2u) != 0u) { }
    sor1_dev_write(VDP_CTRL, 0x8F02u, 2u);
    sor1_dev_write(Z80_BUS, 0u, 2u);
    sor1_w32(0xFFDA00u, 0u);
    sor1_planes_data_clear();
    sor1_palettes_clear();
    sor1_dev_write(Z80_BUS, 0x0100u, 2u);
    sor1_dev_write(VDP_CTRL, 0x93409400u, 4u);
    sor1_dev_write(VDP_CTRL, 0x9500u, 2u);
    sor1_dev_write(VDP_CTRL, 0x96FAu, 2u);
    sor1_dev_write(VDP_CTRL, 0x977Fu, 2u);
    sor1_dev_write(VDP_CTRL, 0xC0000080u, 4u);
    sor1_dev_write(Z80_BUS, 0u, 2u);
    sor1_dev_write(VDP_CTRL, 0x40000010u, 4u);
    for (uint32_t i = 0; i < 16u; i++) sor1_dev_write(VDP_DATA, 0u, 4u);
}
