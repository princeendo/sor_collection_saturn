/* Batch 40: how objects touch each other and the players, an object's end, its sprites,
 * and the shared starts of an animation. */
#include "sor1_game.h"

/* @routine $00A82A
 * Unpack up to four maps to work RAM, one a byte of `list`, the low byte first: a number in
 * the table at $00A85A, from 1, of where to, an Enigma stream and what to add to each cell;
 * 0 is none. Callers read nothing back. */
void sor1_enigma_maps(uint32_t list) {
    for (uint32_t i = 0; i < 4u; i++, list >>= 8) {
        const uint32_t map = list & 0xFFu;
        if (map == 0u) continue;
        const uint8_t *entry = sor1_data(0x00A850u + map * 10u, 10u);
        sor1_enigma_map(sor1_be32(entry + 4), sor1_be32(entry), sor1_be16(entry + 8));
    }
}

/* Whether an object's X on the screen (+$28) lets it hit and be hit. */
static bool in_reach(uint32_t object) {
    const uint16_t x = sor1_r16(object + 0x28u);
    return x >= 0x78u && x < 0x1C8u;
}

/* @routine $00ABA4
 * How two objects touch: 5, the blow (box +2) of `other` meets the object's body (box +3); 4,
 * the object's blow meets the body of `other`; 0, no hit. As sor1_boxes_meet(), it also leaves
 * a side in D6. */
uint8_t sor1_object_touch(uint32_t object, uint32_t other) {
    const uint8_t other_blow = sor1_r8(other + 2u), body = sor1_r8(object + 3u);
    if (other_blow != 0u && body != 0u && sor1_boxes_meet(object, other, other_blow, body)) return in_reach(object) ? 5u : 0u;
    const uint8_t blow = sor1_r8(object + 2u), other_body = sor1_r8(other + 3u);
    if (blow == 0u || other_body == 0u || !sor1_boxes_meet(object, other, other_body, blow)) return 0u;
    return in_reach(object) ? 4u : 0u;
}

/* The first of the listed objects ($FFFB24, counted at $FFFB22), but `object` itself if `own` is
 * false, that touches an object; how (sor1_object_touch()), or 0. */
static uint8_t listed_touch(uint32_t object, bool own, uint32_t *other) {
    uint16_t left = sor1_r16(0xFFFB22u);
    if (left == 0u) return 0u;
    for (uint32_t at = 0xFFFB24u; at < 0xFFFB2Eu; at += 2u) {
        const uint16_t listed = sor1_r16(at);
        if (listed == 0u) continue;
        *other = 0xFF0000u | listed;
        if (own || listed != (object & 0xFFFFu)) {
            const uint8_t touch = sor1_object_touch(object, *other);
            if (touch != 0u) return touch;
        }
        left = (uint16_t)(left - 1u);
        if ((left & 0xFFu) == 0u) break;
    }
    return 0u;
}

/* @routine $00AA34
 * Who touches an object, first the listed objects, then the players in the game: 4 or 5 of
 * sor1_object_touch(), or 1 to 3 of sor1_player_touch(), and the other one (A1); 0, nobody.
 * A player with bit 1 of +$59 is left out; one with bit 0 of +$7C ends the search. */
uint8_t sor1_touch_find(uint32_t object, uint32_t *other) {
    const uint8_t touch = listed_touch(object, false, other);
    if (touch != 0u) return touch;
    for (uint32_t i = 0; i < 2u; i++) {
        const uint32_t player = 0xFFB800u + i * 0x80u;
        if ((sor1_r8(0xFFFF18u) & (1u << i)) == 0u || (sor1_r8(player + 0x59u) & 2u) != 0u) continue;
        if ((sor1_r8(player + 0x7Cu) & 1u) != 0u) return 0u;
        *other = player;
        const uint8_t by_player = sor1_player_touch(object, player);
        if (by_player != 0u) return by_player;
    }
    return 0u;
}

/* @routine $00AA22
 * sor1_touch_find(), noted in both: the other's address at the object's +$3E, the object's at
 * the other's +$7E, and how at the other's +$7C. Callers go on with the other one (A1, now at
 * +$3E). */
uint8_t sor1_touch(uint32_t object) {
    uint32_t other;
    const uint8_t touch = sor1_touch_find(object, &other);
    if (touch != 0u) {
        sor1_w16(object + 0x3Eu, (uint16_t)other);
        sor1_w16(other + 0x7Eu, (uint16_t)object);
        sor1_w8(other + 0x7Cu, touch);
    }
    return touch;
}

/* @routine $00A932
 * What touches an enemy: a listed object (4 or 5 of sor1_object_touch()), or, with two
 * players, the blow of the one that is not at its +$3E: 2, or 0 with that one's +$34 clear. The other
 * one's +$7E and +$7C note it, for the 0 too. Callers test zero and the sign, which the original
 * makes negative for 3; nothing here gives 3. */
uint8_t sor1_touch_other(uint32_t object) {
    uint32_t other;
    uint8_t touch = listed_touch(object, true, &other);
    if (touch == 0u) {
        const uint8_t body = sor1_r8(object + 3u);
        if (sor1_r8(0xFFFF18u) != 3u) return 0u;
        other = sor1_r16(object + 0x3Eu) == 0xB800u ? 0xFFB880u : 0xFFB800u;
        if (sor1_r16(other + 0x64u) == 0u || body == 0u || !sor1_box_meets(object, other + 0x66u, body)) return 0u;
        touch = sor1_r8(other + 0x34u) != 0u ? 2u : 0u;
    }
    sor1_w16(other + 0x7Eu, (uint16_t)object);
    sor1_w8(other + 0x7Cu, touch);
    return touch;
}

/* @routine $00A9BA
 * Whether an enemy is hit: -1, by a blow that gives it another state (+$30) and, for 4 and 5
 * of sor1_touch() but not from a type $0C, takes strength (+$32); 1, its own blow meets a player, whose +$7D goes to `kind`
 * (D5) and is cleared; 0, nothing. The other one (A1) is at +$3E. */
int8_t sor1_enemy_hit(uint32_t enemy, uint8_t *kind) {
    const uint8_t touch = sor1_touch(enemy);
    if (touch == 0u) return 0;
    const uint32_t other = 0xFF0000u | sor1_r16(enemy + 0x3Eu);
    if (touch == 1u) {
        *kind = sor1_r8(other + 0x7Du);
        sor1_w8(other + 0x7Du, 0u);
        return 1;
    }
    if (touch == 2u) {
        sor1_w16(enemy + 0x30u, 0x0200u);
    } else if (touch == 3u) {
        sor1_w16(enemy + 0x30u, 0x0500u);
    } else if (sor1_r8(other) == 0x0Cu) {
        sor1_w16(enemy + 0x30u, 0x0400u);
    } else {
        sor1_w16(enemy + 0x30u, 0x0300u);
        const uint8_t less = other < 0xFFC900u ? 2u : sor1_r8(other + 0x34u);
        sor1_w16(enemy + 0x32u, (uint16_t)(sor1_r16(enemy + 0x32u) - less));
    }
    return -1;
}

/* @routine $00B17E
 * End an object: clear its 128 bytes. */
void sor1_object_end(uint32_t object) { sor1_object_clear(object); }

enum { LINK = 0xFFFA02, SPRITES_LEFT = 0xFFFA03, FRAMES = 0xFFFA40, SPRITE_AT = 0xFFFB04 };

/* The sprites of a frame, at screen X `x` and Y `y`: `count` + 1 pieces of five bytes (Y, size,
 * cell, X), added to the VDP's list at $FFFB04. A piece off the screen's sides leaves its first
 * six bytes there, for the next to write over. */
static void frame_sprites(uint32_t object, uint32_t from, uint32_t count, uint16_t x, uint16_t y, bool flipped) {
    const uint16_t tile = sor1_r16(object + 0x0Eu);
    const uint16_t front = (sor1_r8(object + 1u) & 0x10u) != 0u ? 0x8000u : 0u;
    uint32_t to = 0xFF0000u | sor1_r16(SPRITE_AT);
    for (uint32_t left = count + 1u; left != 0u && sor1_r8(SPRITES_LEFT) != 0u; left--, from += 5u) {
        const uint16_t at_y = (uint16_t)((int8_t)sor1_data(from, 1u)[0] + y);
        if (sor1_piece_off_y(at_y)) continue; /* the packs may not hold the rest of it */
        const uint8_t *piece = sor1_data(from, 5u);
        sor1_w16(to, at_y);
        sor1_w8(to + 2u, piece[1]);
        sor1_w8(LINK, sor1_r8(LINK) + 1u);
        sor1_w8(to + 3u, sor1_r8(LINK));
        const uint16_t cell = (uint16_t)(sor1_be16(piece + 2) ^ (flipped ? 0x0800u : 0u));
        sor1_w16(to + 4u, (uint16_t)(cell + tile) | front);
        uint8_t dx = piece[4];
        if (flipped) dx = (uint8_t)-(dx + ((piece[1] * 2u + 8u) & 0xF8u));
        const uint16_t at_x = (uint16_t)((int8_t)dx + x);
        if (sor1_piece_off_x(at_x)) continue;
        sor1_w16(to + 6u, at_x);
        to += 8u;
        sor1_w8(SPRITES_LEFT, sor1_r8(SPRITES_LEFT) - 1u);
    }
    sor1_w16(SPRITE_AT, (uint16_t)to);
}

/* @routine $00AF46
 * Draw an object: its place on the screen (+$28, +$2C), the sprites of its frame and the frame's
 * boxes (+2, +3), then, with bit 2 of +1, the time to its next frame. One too far off
 * the screen ends, unless bit 3 of +1 or $FFFA1A keeps it (type 5 never is); with bit 1 of
 * +1 its place does not follow the camera. */
void sor1_object_draw(uint32_t object) {
    uint32_t at = sor1_r32(object + 4u);
    if (at == 0u) return;
    at += (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(at + (uint32_t)(int32_t)(int16_t)sor1_r16(object + 8u), 2u));
    const uint8_t frames = sor1_data(at, 1u)[0];
    sor1_w8(FRAMES, frames);
    const uint8_t flags = sor1_r8(object + 1u);
    uint16_t x = (uint16_t)(sor1_r16(object + 0x10u) + 0x80u);
    uint16_t y = (uint16_t)(((int16_t)sor1_r16(object + 0x14u) >> 1) + sor1_r16(object + 0x18u) + 0x80u);
    if ((flags & 2u) == 0u) {
        x = (uint16_t)(x - sor1_r16(0xFFE002u));
        y = (uint16_t)(y - sor1_r16(0xFFE00Eu));
    }
    const bool shot = sor1_r8(object) == 5u;
    if (shot || ((flags & 8u) == 0u && sor1_r16(0xFFFA1Au) == 0u)) {
        if ((int16_t)x >= 0x500 || (int16_t)x < (shot ? -0x80 : -0x380) || y >= 0x200u || y < 0x10u) {
            sor1_list_leave(object);
            sor1_object_end(object);
            return;
        }
    }
    sor1_w16(object + 0x28u, x);
    sor1_w16(object + 0x2Cu, y);
    const uint16_t step = (uint16_t)(sor1_be16(sor1_data(at + 2u + sor1_r8(object + 0x0Au) * 2u, 2u)) - 2u);
    const bool flipped = (step & 0x8000u) != 0u;
    uint32_t frame = at + 2u + (step & 0x7FFFu);
    const uint8_t count = sor1_data(frame, 1u)[0];
    if (count < 0x80u) {
        frame += flipped ? 3u : 1u;
        const uint8_t *boxes = sor1_data(frame, 2u);
        sor1_w8(object + 2u, boxes[0]);
        sor1_w8(object + 3u, boxes[1]);
        frame = sor1_frame_cells(object, frame + (flipped ? 2u : 4u));
        frame_sprites(object, frame, count, x, y, flipped);
    }
    sor1_w8(object + 1u, flags & 0x7Fu);
    if ((flags & 4u) == 0u) return;
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x0Du) - 1u);
    sor1_w8(object + 0x0Du, left);
    if (left != 0u) return;
    sor1_w8(object + 0x0Du, sor1_r8(object + 0x0Cu));
    const uint8_t next = (uint8_t)(sor1_r8(object + 0x0Au) + 1u);
    sor1_w8(object + 0x0Au, next < frames ? next : 0u);
}

/* @routine $00B1D6
 * sor1_state_next() with animation 0 of the table. */
void sor1_state_next_0(uint32_t object, uint32_t animations, uint16_t tile) { sor1_state_next(object, animations, 0u, tile); }
/* @routine $00B1DA
 * With the table's second animation. */
void sor1_state_next_2(uint32_t object, uint32_t animations, uint16_t tile) { sor1_state_next(object, animations, 2u, tile); }
/* @routine $00B1DE
 * With the third. */
void sor1_state_next_4(uint32_t object, uint32_t animations, uint16_t tile) { sor1_state_next(object, animations, 4u, tile); }

/* @routine $00B372
 * A jump to $015794: an object with five states (+$30). 0 sets it up; 1 waits; 2 starts
 * the animation that +$58 asks for; 3 waits until +$58 is set, then starts the one that follows it; 4 shows
 * one of two still frames, by the sign of +$58. 3 and 4 go on to 1. */
void sor1_object_33b(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0u:
        sor1_w8(object + 1u, (sor1_r8(object + 1u) & 0xDEu) | 0x4Cu);
        sor1_state_next_2(object, 0x034B94u, 0x225Cu);
        break;
    case 2u: {
        const uint8_t asked = sor1_r8(object + 0x58u);
        sor1_w16(object + 0x0Eu, 0x2343u);
        sor1_w8(object + 0x58u, 0u);
        sor1_animation_start(object, sor1_r32(object + 4u), asked != 0u ? 0x0Cu : 0x0Eu);
        sor1_w8(object + 0x30u, 3u);
        break;
    }
    case 3u:
        if (sor1_r8(object + 0x58u) == 0u) return;
        sor1_w8(object + 0x58u, 0u);
        sor1_animation_start(object, sor1_r32(object + 4u), (sor1_r16(object + 8u) & 2u) != 0u ? 0x10u : 0x12u);
        sor1_w8(object + 0x30u, 1u);
        break;
    case 4u:
        sor1_w16(object + 0x0Eu, 0x23FEu);
        sor1_w16(object + 8u, sor1_r8(object + 0x58u) >= 0x80u ? 0x1Eu : 0x1Cu);
        sor1_w8(object + 0x0Au, 0u);
        sor1_w16(object + 0x58u, 0u);
        sor1_w8(object + 0x30u, 1u);
        break;
    default: break;
    }
}
