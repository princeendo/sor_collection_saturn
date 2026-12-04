/*
 * Sprite building (M2.2b). Refactored from the EXP-0043 seed
 * (tools/host_ref/sor2_lifted_seed/sor2/sor2_020d0e.c) with its register,
 * condition code and cycle bookkeeping removed.
 */
#include "sor2_game.h"

enum {
    SPRITE_BUFFER = 0xFFEC80u,    /* 8-byte Mega Drive sprite entries */
    SPRITE_COUNT = 0xFFFC14u,     /* entries used; the last link number */
    SPRITE_LIMIT = 0x50u,
    CAMERAS = 0xFFFC1Au,          /* two cameras, 8 bytes apart: X word, Y word at +4 */
    SPRITE_BASE_ATTR = 0xFFFC5Eu, /* added to every tile word */
    SCROLL_Y_OFFSET = 0xFFFC64u,
};

/* Object fields used here. */
enum {
    OBJ_X = 0x02u,
    OBJ_Y = 0x06u,
    OBJ_TILE_BASE = 0x0Au,
    OBJ_FACING = 0x0Fu,      /* bit 0: mirrored */
    OBJ_SCRIPT = 0x12u,      /* long: animation script */
    OBJ_FRAME_TIMER = 0x16u,
    OBJ_FRAME_COUNT = 0x18u,
    OBJ_FRAME_OFFSET = 0x1Cu, /* word: the current frame's offset in the script */
    OBJ_FLAGS = 0x1Eu,       /* bit 0 script ended, 2 scrolls with a camera, 3 which
                                camera, 4 visible, 7 copy the frame's long to +$B4 */
    OBJ_FRAME_EXTRA = 0xB4u,
};

/*
 * @routine $020D0E
 *
 * Append the sprites of one object's current animation frame to the sprite
 * buffer. The script at +$12 holds, at the frame offset + 2, a pointer to
 * the frame: a word (pieces - 1), a long (copied to +$B4 when flag 7 is
 * set), then 6-byte pieces: X offset when mirrored, X offset, Y offset
 * (signed bytes), size byte, tile word. Each piece is placed at the
 * object's position (+$80, the sprite table origin), moved by a camera when
 * the object scrolls, dropped when its corner is outside X $60-$1BF or Y
 * $60-$16F, and appended with the next link number until the buffer holds
 * $50 sprites.
 *
 * On the script's last tick (frame timer and frame count both 1) flag 0 is
 * set first; an object without flag 4 draws nothing.
 *
 * Callers ($020BDC, $022F64 loops) keep the object and loop count in their
 * own variables; no register the 68000 routine leaves is read after it.
 */
void sor2_build_sprites(uint32_t obj) {
    if (sor2_r16(obj + OBJ_FRAME_TIMER) == 1u && sor2_r16(obj + OBJ_FRAME_COUNT) == 1u) {
        sor2_w8(obj + OBJ_FLAGS, (uint8_t)(sor2_r8(obj + OBJ_FLAGS) | 0x01u));
    }
    const uint8_t flags = sor2_r8(obj + OBJ_FLAGS);
    if ((flags & 0x10u) == 0u) {
        return;
    }

    const uint32_t script = sor2_r32(obj + OBJ_SCRIPT);
    const int16_t frame_offset = (int16_t)sor2_r16(obj + OBJ_FRAME_OFFSET);
    const uint32_t frame = sor2_be32(sor2_data(script + (uint32_t)(int32_t)frame_offset + 2u, 4u));
    const uint32_t pieces = (uint32_t)sor2_be16(sor2_data(frame, 2u)) + 1u; /* DBF: count + 1 */
    /* The frame: its count, the extra long, then six bytes a piece; one
     * lookup for all of it (a lookup per piece cost twice the 68000's
     * time on the SH-2, research/m2.2b-sor2-slice.md). */
    const uint8_t *const data = sor2_data(frame, 6u + 6u * pieces);
    if ((flags & 0x80u) != 0u) {
        sor2_w32(obj + OBJ_FRAME_EXTRA, sor2_be32(data + 2));
    }

    /* Nothing below writes the object, the cameras or the scroll offset, so
     * they are read once (the 68000 rereads them per piece). */
    const uint16_t flip = (sor2_r8(obj + OBJ_FACING) & 0x01u) != 0u ? 0x0800u : 0u;
    const unsigned x_byte = flip != 0u ? 0u : 1u;
    uint16_t origin_x = (uint16_t)(0x80u + sor2_r16(obj + OBJ_X));
    uint16_t origin_y = (uint16_t)(0x80u + sor2_r16(obj + OBJ_Y));
    if ((flags & 0x04u) != 0u) {
        const uint32_t camera = CAMERAS + (flags & 0x08u);
        origin_x = (uint16_t)(origin_x + sor2_r16(camera));
        origin_y = (uint16_t)(origin_y - sor2_r16(SCROLL_Y_OFFSET) - sor2_r16(camera + 4u));
    }
    const uint16_t tile_base = sor2_r16(obj + OBJ_TILE_BASE);
    const uint16_t base_attr = sor2_r16(SPRITE_BASE_ATTR);

    uint16_t count = sor2_r16(SPRITE_COUNT);
    uint32_t slot = SPRITE_BUFFER + (uint32_t)(int32_t)(int16_t)(uint16_t)(count << 3);
    for (uint32_t i = 0; i < pieces; i++) {
        if (count == SPRITE_LIMIT) {
            return;
        }
        const uint8_t *const piece = data + 6u + 6u * i;
        const uint16_t x = (uint16_t)(origin_x + (uint16_t)(int16_t)(int8_t)piece[x_byte]);
        const uint16_t y = (uint16_t)(origin_y + (uint16_t)(int16_t)(int8_t)piece[2]);
        if (x < 0x60u || x >= 0x1C0u || y < 0x60u || y >= 0x170u) {
            continue;
        }
        count++;
        sor2_w16(SPRITE_COUNT, count);
        const uint16_t attr = (uint16_t)((uint16_t)((sor2_be16(piece + 4) + tile_base) ^ flip) + base_attr);
        sor2_w16(slot, y);
        sor2_w16(slot + 2u, (uint16_t)(((uint16_t)piece[3] << 8) + count));
        sor2_w16(slot + 4u, attr);
        sor2_w16(slot + 6u, x);
        slot += 8u;
    }
}

enum {
    DRAW_ORDER = 0xFFFCE0u, /* 14 words: object offsets from $FFEF00 + $24 */
    DRAW_ENTRIES = 14u,
    OBJECTS = 0xFFEF00u,
};

/* The object an entry addresses is in use (its word +0 nonzero). */
static int draw_in_use(uint16_t entry) {
    return sor2_r16(OBJECTS + (uint32_t)(int32_t)(int16_t)entry - 0x24u) != 0u;
}

/* Its depth: the word +$24 (the Y of its shadow position). */
static uint16_t draw_depth(uint16_t entry) { return sor2_r16(OBJECTS + (uint32_t)(int32_t)(int16_t)entry); }

/*
 * @routine $021F6A
 *
 * Rebuild the draw order of the fourteen large objects at $FFFCE0: the six
 * $80-byte objects at $FFF700, then the eight $100-byte objects at $FFEF00,
 * each as its offset from $FFEF00 + $24. Then a selection pass: for each
 * position i and each later position j whose object is in use, exchange the
 * two when depth(i) >= depth(j) (unsigned; equal depths are exchanged too).
 * An unused object at i ends that position's pass. The object pass draws
 * the list from its end, so the nearest objects go to the sprite buffer
 * first. Its caller ($020BDC) sets every register it uses afterwards.
 */
void sor2_sort_draw_order(void) {
    uint16_t order[DRAW_ENTRIES];
    for (uint32_t i = 0u; i < 6u; i++) {
        order[i] = (uint16_t)(0x0824u + 0x80u * i);
    }
    for (uint32_t i = 0u; i < 8u; i++) {
        order[6u + i] = (uint16_t)(0x0024u + 0x100u * i);
    }
    for (uint32_t i = 0u; i + 1u < DRAW_ENTRIES; i++) {
        for (uint32_t j = i + 1u; j < DRAW_ENTRIES; j++) {
            if (!draw_in_use(order[i])) {
                break;
            }
            if (!draw_in_use(order[j])) {
                continue;
            }
            if (draw_depth(order[i]) >= draw_depth(order[j])) {
                const uint16_t t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    }
    for (uint32_t i = 0u; i < DRAW_ENTRIES; i++) {
        sor2_w16(DRAW_ORDER + 2u * i, order[i]);
    }
}

enum {
    PAUSED = 0xFFFC3Fu,
    CAMERA2_X = 0xFFFC22u,
    CAMERA2_Y = 0xFFFC26u,
    EFFECT_ATTRS = 0x021E6Cu, /* cartridge: tile attributes per frame */
    EFFECT_SIZES = 0x021E82u, /* cartridge: size byte, half extent byte per frame */
};

enum {
    OBJ_SHADOW_X = 0x20u,
    OBJ_SHADOW_Y = 0x24u,
    OBJ_EFFECTS = 0x49u,      /* bit 3: an effect sprite is showing */
    OBJ_EFFECT_FRAME = 0x6Cu, /* byte, even part selects the frame */
    OBJ_EFFECT_LIFE = 0x6Du,
    OBJ_EFFECT_DX = 0x6Eu,
    OBJ_EFFECT_DY = 0x70u,
};

/*
 * @routine $021E98
 *
 * An object's effect sprite and its countdown. While bit 3 of +$49 is set,
 * the frame byte (+$6C, even part) selects tile attributes and a size word
 * from the tables at $021E6C and $021E82 (size byte, then half the extent,
 * which centres the sprite). Frames $0C and up sit at the object's shadow
 * position (+$20, +$24); lower frames at its position moved by +$6E toward
 * the facing side and up by +$70. Both follow the second camera and the
 * scroll offset, are culled as $020D0E's pieces are, and are appended
 * without checking the $50 limit, as the original does. Then, unless the
 * game is paused, the frame and lifetime bytes count down, and a lifetime
 * gone negative clears bit 3. Callers ($020BDC) keep A5 and D6; no other
 * register is read after it.
 */
void sor2_effect_sprite(uint32_t obj) {
    if ((sor2_r8(obj + OBJ_EFFECTS) & 0x08u) != 0u) {
        const uint16_t count = sor2_r16(SPRITE_COUNT);
        const uint32_t slot = SPRITE_BUFFER + (uint32_t)(int32_t)(int16_t)(uint16_t)(count << 3);
        const uint8_t frame = sor2_r8(obj + OBJ_EFFECT_FRAME);
        const uint32_t index = frame & 0xFEu;
        const uint16_t attr = (uint16_t)(sor2_be16(sor2_data(EFFECT_ATTRS + index, 2u)) |
                                         sor2_r16(SPRITE_BASE_ATTR));
        const uint16_t size = sor2_be16(sor2_data(EFFECT_SIZES + index, 2u));
        const uint16_t half = (uint16_t)(size & 0x00FFu);
        uint16_t x;
        uint16_t y;
        if (frame >= 0x0Cu) {
            y = (uint16_t)(sor2_r16(obj + OBJ_SHADOW_Y) + 0x80u - sor2_r16(SCROLL_Y_OFFSET) -
                           sor2_r16(CAMERA2_Y));
            x = (uint16_t)(sor2_r16(obj + OBJ_SHADOW_X) + 0x80u + sor2_r16(CAMERA2_X));
        } else {
            y = (uint16_t)(sor2_r16(obj + OBJ_Y) + 0x80u - sor2_r16(SCROLL_Y_OFFSET) -
                           sor2_r16(CAMERA2_Y) - sor2_r16(obj + OBJ_EFFECT_DY));
            x = (uint16_t)(sor2_r16(obj + OBJ_X) + 0x80u + sor2_r16(CAMERA2_X));
            if ((sor2_r8(obj + OBJ_FACING) & 0x01u) != 0u) {
                x = (uint16_t)(x + sor2_r16(obj + OBJ_EFFECT_DX));
            } else {
                x = (uint16_t)(x - sor2_r16(obj + OBJ_EFFECT_DX));
            }
            x = (uint16_t)(x - half);
        }
        y = (uint16_t)(y - half);
        if (x >= 0x60u && x < 0x1C0u && y >= 0x60u && y < 0x170u) {
            const uint16_t link = (uint16_t)(count + 1u);
            sor2_w16(SPRITE_COUNT, link);
            sor2_w16(slot, y);
            sor2_w16(slot + 2u, (uint16_t)((size & 0xFF00u) + link));
            sor2_w16(slot + 4u, attr);
            sor2_w16(slot + 6u, x);
        }
    }
    if (sor2_r8(PAUSED) != 0u) {
        return;
    }
    sor2_w8(obj + OBJ_EFFECT_FRAME, (uint8_t)(sor2_r8(obj + OBJ_EFFECT_FRAME) - 1u));
    const uint8_t life = (uint8_t)(sor2_r8(obj + OBJ_EFFECT_LIFE) - 1u);
    sor2_w8(obj + OBJ_EFFECT_LIFE, life);
    if ((life & 0x80u) != 0u) {
        sor2_w8(obj + OBJ_EFFECTS, (uint8_t)(sor2_r8(obj + OBJ_EFFECTS) & ~0x08u));
    }
}

enum { OBJ_MARKER = 0x5Eu };

/*
 * @routine $021DD8
 *
 * One fixed marker sprite for an object. A visible object (flag 4) with
 * +$5E nonzero and bit 15 of +$0A clear gets one sprite (size byte $0C,
 * tile attributes $06B4 OR $FFFC5E) at X + $70, shadow Y + $7A, moved by
 * its camera when it scrolls with one, culled outside $60-$1BF in both X and
 * Y (wider in Y than $020D0E), and appended unless the buffer holds $50
 * sprites. What the marker shows is not established. Its caller ($020BDC)
 * keeps A5 and D6; no other register is read after it.
 */
void sor2_marker_sprite(uint32_t obj) {
    const uint8_t flags = sor2_r8(obj + OBJ_FLAGS);
    if ((flags & 0x10u) == 0u || sor2_r16(obj + OBJ_MARKER) == 0u ||
        (sor2_r8(obj + OBJ_TILE_BASE) & 0x80u) != 0u) {
        return;
    }
    const uint16_t count = sor2_r16(SPRITE_COUNT);
    const uint32_t slot = SPRITE_BUFFER + (uint32_t)(int32_t)(int16_t)(uint16_t)(count << 3);
    uint16_t x = (uint16_t)(0x70u + sor2_r16(obj + OBJ_X));
    uint16_t y = (uint16_t)(0x7Au + sor2_r16(obj + OBJ_SHADOW_Y));
    if ((flags & 0x04u) != 0u) {
        const uint32_t camera = CAMERAS + (flags & 0x08u);
        x = (uint16_t)(x + sor2_r16(camera));
        y = (uint16_t)(y - sor2_r16(SCROLL_Y_OFFSET) - sor2_r16(camera + 4u));
    }
    if (x < 0x60u || x >= 0x1C0u || y < 0x60u || y >= 0x1C0u || count == SPRITE_LIMIT) {
        return;
    }
    const uint16_t link = (uint16_t)(count + 1u);
    sor2_w16(SPRITE_COUNT, link);
    sor2_w16(slot, y);
    sor2_w16(slot + 2u, (uint16_t)(0x0C00u + link));
    sor2_w16(slot + 4u, (uint16_t)(0x06B4u | sor2_r16(SPRITE_BASE_ATTR)));
    sor2_w16(slot + 6u, x);
}
