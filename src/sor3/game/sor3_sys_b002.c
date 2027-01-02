/* The pads, small copies, the palette, the random number, the frame wait and an object's
 * sprites. */
#include <string.h>

#include "sor3_b002.h"

/* The pads' and the demo's bytes have a 1 for a button that is up, where `up` is said. */
enum {
    DEMO = 0xFFFB13,        /* a demo plays: its buttons come from the cartridge */
    SPRITES = 0xFFF200,     /* the sprite list: 8 bytes each */
    SPRITE_COUNT = 0xFFF606,
    SPRITES_MAX = 0x50,
    CAMERA_X = 0xFFF710,
    CAMERA_Y = 0xFFF718,
    PALETTE = 0xFFFA00,
    PALETTE_NEW = 0xFFF500,
    RANDOM = 0xFFFF00,
    WAIT = 0xFFF501,
    NEXT_ROW = 0x800000,    /* 128 bytes on in VRAM, in the VDP's command */
};

/* @routine $000C52
 * Rows of cells to a plane. `rows` and `columns` are less one. Returns the command for the
 * row after. */
uint32_t sor3_cells_rows(uint32_t src, uint32_t command, uint16_t rows, uint16_t columns) {
    const uint32_t n = columns + 1u;
    for (uint32_t row = 0u; row <= rows; row++, src += 2u * n, command += NEXT_ROW) {
        sor3_dev_write(SOR3_VDP_CTRL, command, 4u);
        sor3_dev_cells(sor3_data(src, 2u * n), n);
    }
    return command;
}

/* @routine $000C72
 * The same with one cell throughout. */
uint32_t sor3_cells_fill(uint16_t cell, uint32_t command, uint16_t rows, uint16_t columns) {
    for (uint32_t row = 0u; row <= rows; row++, command += NEXT_ROW) {
        sor3_dev_write(SOR3_VDP_CTRL, command, 4u);
        for (uint32_t i = 0u; i <= columns; i++) sor3_dev_write(SOR3_VDP_DATA, cell, 2u);
    }
    return command;
}

/* @routine JP $001FAE
 * Japan's reading of a pad: the buttons held and the new ones of the first eight, then the
 * same for the four that a pad of six has more. Returns the next pad's place. */
uint32_t sor3_jp_pad_read(uint32_t pad, uint32_t port, uint32_t demo) {
    sor3_dev_write(port + 6u, 0x40u, 1u);
    sor3_dev_write(port, 0x40u, 1u);
    const uint32_t first = sor3_dev_read(port, 1u) & 0x3Fu;
    sor3_dev_write(port, 0u, 1u);
    const uint32_t second = sor3_dev_read(port, 1u);
    uint32_t held = ~(first | (second << 2 & 0xC0u)) & 0xFFu;
    uint32_t fresh = held ^ sor3_r8(pad);
    if (sor3_r8(DEMO) != 0u) {
        const uint32_t at = sor3_r32(demo);
        const uint8_t *const step = sor3_data(at, 2u);
        held = (held & 0x80u) | step[0];
        fresh = (fresh & 0x80u) | step[1];
        sor3_w32(demo, at + 2u);
    }
    sor3_w8(pad, (uint8_t)held);
    sor3_w8(pad + 1u, (uint8_t)(held & fresh));

    pad += 2u;
    sor3_w8(pad, sor3_r8(pad) & 0xDFu);
    sor3_dev_write(port, 0x40u, 1u);
    (void)sor3_dev_read(port, 1u);
    sor3_dev_write(port, 0u, 1u);
    (void)sor3_dev_read(port, 1u);
    sor3_dev_write(port, 0x40u, 1u);
    (void)sor3_dev_read(port, 1u);
    sor3_dev_write(port, 0u, 1u);
    const bool six = (sor3_dev_read(port, 1u) & 0x0Fu) == 0u;
    sor3_dev_write(port, 0x40u, 1u);
    if (six) {
        held = ~sor3_dev_read(port, 1u) & 0xFFu;
        fresh = held ^ sor3_r8(pad);
        held = (held | 0x20u) & 0xEFu;
        sor3_w8(pad, (uint8_t)held);
        sor3_w8(pad + 1u, (uint8_t)(held & fresh));
        sor3_dev_write(port, 0x40u, 1u);
    } else {
        sor3_w16(pad, 0u);
        if (first == second) sor3_w8(pad, 0x10u); /* no pad */
    }
    if (sor3_r8(DEMO) != 0u) sor3_w16(pad, 0u);
    return pad + 2u;
}

/* @routine $000EE4
 * Keep a pad's buttons, and which of them are new. Returns the new ones. */
uint8_t sor3_pad_put(uint32_t pad, uint8_t up) {
    const uint8_t held = (uint8_t)~up;
    const uint8_t fresh = held & (uint8_t)(held ^ sor3_r8(pad));
    sor3_w8(pad, held);
    sor3_w8(pad + 1u, fresh);
    return fresh;
}

/* @routine $000F06
 * In a demo the buttons come from its list, but for the start button. The upper byte, a pad's
 * further buttons, is then 0; else it stays. */
uint16_t sor3_pad_demo(uint16_t up, uint32_t demo) {
    if (sor3_r8(DEMO) == 0u) return up;
    const uint32_t at = sor3_r32(demo);
    sor3_w32(demo, at + 2u);
    return (uint8_t)~(((uint32_t)~up & 0x80u) | *sor3_data(at, 1u));
}

/* @routine $00107A
 * 16 bytes of work RAM: `value` four times. */
void sor3_fill16(uint32_t to, uint32_t value) {
    for (uint32_t i = 0u; i < 16u; i += 4u) sor3_w32(to + i, value);
}

/* @routine $0010B4
 * 32 bytes of the VDP's data. */
void sor3_vdp_fill32(uint32_t value) {
    for (uint32_t i = 0u; i < 8u; i++) sor3_dev_write(SOR3_VDP_DATA, value, 4u);
}

/* @routine $0010F6
 * 32 bytes to work RAM. The two overlap where a caller moves a list
 * down by 4 bytes. */
void sor3_copy32(uint32_t src, uint32_t dst) { memmove(&g_wram[dst & 0xFFFFu], sor3_data(src, 32u), 32u); }

/* @routine $001120
 * 80 bytes to the VDP. */
void sor3_vdp_copy80(uint32_t src) { sor3_dev_tiles(sor3_data(src, 80u), 80u); }

/* @routine $00114A
 * The next random number. Callers use the low word or less of it. */
uint32_t sor3_random(void) {
    uint32_t seed = sor3_r32(RANDOM);
    if (seed == 0u) seed = 0x2A6D365Au;
    const uint32_t next = seed * 41u;
    const uint32_t sum = (next + (next >> 16)) & 0xFFFFu;
    sor3_w32(RANDOM, sum << 16 | (next & 0xFFFFu));
    return (seed & 0xFFFF0000u) | sum;
}

/* @routine $001180
 * A list of colours to the palette. The bits that a colour does not use say where it goes, and
 * bit 0 that it is the last. Returns the address after the list. */
uint32_t sor3_colours(uint32_t src) {
    uint16_t colour;
    do {
        colour = sor3_be16(sor3_data(src, 2u));
        const uint32_t place = (colour & 0x10u) | colour >> 12 | (colour & 0x100u) >> 3;
        sor3_w8(PALETTE_NEW, 1u);
        sor3_w16(PALETTE + 2u * place, colour & 0x0EEEu);
        src += 2u;
    } while ((colour & 1u) == 0u);
    return src;
}

/* @routine $0011B8
 * Wait for the next frame: the VBlank interrupt clears the flag. */
void sor3_wait_frame(void) {
    sor3_w8(WAIT, 0xFFu);
    do sor_yield_frame();
    while (sor3_r8(WAIT) != 0u);
}

/* A part of a frame: y, the VDP's size, the cell's two bytes, x. */
enum { PART = 5 };

static void sprite_add(uint32_t object, const uint8_t *part, uint16_t cell, uint16_t x, uint16_t y) {
    const uint32_t count = sor3_r16(SPRITE_COUNT);
    const uint32_t to = SPRITES + 8u * count;
    sor3_w16(to, y);
    sor3_w8(to + 2u, part[1]);
    sor3_w8(to + 3u, (uint8_t)(count + 1u));
    sor3_w16(to + 4u, (uint16_t)(cell + sor3_r16(object + 0x0Au)));
    sor3_w16(to + 6u, x);
    sor3_w16(SPRITE_COUNT, (uint16_t)(count + 1u));
}

/* @routine $001B48
 * An object's parts to the sprite list, those on the screen, while there is room. */
void sor3_sprites(uint32_t object, uint32_t parts, uint32_t count, uint16_t x, uint16_t y) {
    if (sor3_r16(SPRITE_COUNT) == SPRITES_MAX) return;
    const uint8_t *part = sor3_data(parts, count * PART);
    for (; count != 0u && sor3_r16(SPRITE_COUNT) != SPRITES_MAX; count--, part += PART) {
        const int16_t py = (int16_t)(y + (int8_t)part[0]);
        const int16_t px = (int16_t)(x + (int8_t)part[4]);
        if (py < 0x60 || py > 0x170 || px < 0x60 || px > 0x1C0) continue;
        sprite_add(object, part, sor3_be16(part + 2), (uint16_t)px, (uint16_t)py);
    }
}

/* @routine $001BBE
 * The same for an object that looks to the left. */
void sor3_sprites_flipped(uint32_t object, uint32_t parts, uint32_t count, uint16_t x, uint16_t y) {
    if (sor3_r16(SPRITE_COUNT) == SPRITES_MAX) return;
    const uint8_t *part = sor3_data(parts, count * PART);
    for (; count != 0u && sor3_r16(SPRITE_COUNT) != SPRITES_MAX; count--, part += PART) {
        const uint16_t py = (uint16_t)(y + (int8_t)part[0]);
        const uint32_t width = (2u * part[1] + 8u) & 0xF8u;
        const uint16_t px = (uint16_t)(x + (int8_t)(uint8_t)(0u - (part[4] + width)));
        if (py < 0x60u || py >= 0x170u || px < 0x60u || px >= 0x1C0u) continue;
        sprite_add(object, part, sor3_be16(part + 2) ^ 0x0800u, px, py);
    }
}

/* @routine $001A98
 * Draw an object's frame, and before it the parts that its record names once. One far off the
 * screen is taken out of the game. */
void sor3_object_draw(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0x1Eu);
    if ((sor3_r16(object) & 0xFFFEu) == 0u || (flags & 0x10u) == 0u) return;
    const uint32_t frames = sor3_r32(object + 0x12u);
    const uint32_t entry = sor3_be32(sor3_data(frames + (uint32_t)(int16_t)sor3_r16(object + 0x1Cu) + 2u, 4u));
    const uint32_t frame = entry & ~1u;
    const uint8_t *const head = sor3_data(frame, 3u);
    const uint32_t count = sor3_be16(head) + 1u;
    sor3_w8(object + 0x32u, head[2]);
    uint16_t x = (uint16_t)(sor3_r16(object + 2u) + 0x80u);
    uint16_t y = (uint16_t)(sor3_r16(object + 6u) + 0x80u);
    if ((flags & 4u) != 0u) {
        x = (uint16_t)(x - sor3_r16(CAMERA_X));
        y = (uint16_t)(y - sor3_r16(CAMERA_Y));
    }
    const uint8_t more = sor3_r8(object + 0x5Bu);
    if ((more & 1u) == 0u && (flags & 8u) == 0u &&
        ((int16_t)x >= 0x300 || (int16_t)x < -0x80 || (int16_t)y > 0x200)) {
        sor3_w16(object, 0u);
        sor3_w8(object + 0x6Fu, 0u);
        sor3_w8(object + 0x1Eu, 0u);
        sor3_w8(object + 0x58u, 0u);
        sor3_w8(object + 0x5Bu, 0u);
        return;
    }
    const bool flipped = ((entry ^ sor3_r8(object + 0x0Fu)) & 1u) != 0u;
    void (*const draw)(uint32_t, uint32_t, uint32_t, uint16_t, uint16_t) = flipped ? sor3_sprites_flipped : sor3_sprites;
    sor3_w8(object + 0x5Bu, more & 0xFBu);
    if ((more & 4u) != 0u) {
        const uint32_t own = sor3_r16_address(object + 0x7Cu);
        draw(object, own + 2u, sor3_r16(own) + 1u, x, y);
    }
    draw(object, frame + 6u, count, x, y);
}
