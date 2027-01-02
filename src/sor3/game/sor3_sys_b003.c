/* An object's animation, shadow and mark, and what the floor of a level does to objects. */
#include "sor3_b003.h"

/* An object's fields. */
enum {
    PLACE_X = 0x40, PLACE_Y = 0x44, /* in the level; the height is at +$3C */
    LOOK = 0x0A,                    /* what is added to each cell; bit 15: in front */
};
enum { SPRITES = 0xFFF200, SPRITE_COUNT = 0xFFF606, CAMERA_X = 0xFFF710, CAMERA_Y = 0xFFF718 };

/* The cells of a sprite, by its size; the animations of each kind. */
SOR3_ADDR(k_cells, 0x001D3A, 0x002D0C, 0x001D3A);
SOR3_ADDR(k_animations, 0x001D4A, 0x002D1C, 0x001D4A);

/* @routine $001C44
 * Queue an object to be drawn and take its animation one frame on. */
void sor3_animate(uint32_t object) {
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xFEu);
    if ((sor3_r8(object + 0x1Eu) & 0x10u) == 0u || (sor3_r16(object) & 0xFFFEu) == 0u) return;
    const uint32_t queue = sor3_r16(0xFFF624);
    sor3_w16(0xFFDE00u + (uint32_t)(int32_t)(int16_t)queue, (uint16_t)object);
    sor3_w16(0xFFF624, (uint16_t)(queue + 2u));

    const uint32_t wanted = sor3_r16(object + 0x0Eu) & 0xFFFEu;
    bool next = false, first = wanted != sor3_r16(object + 0x10u);
    if (!first && (sor3_r8(object + 0x1Eu) & 0x02u) == 0u) {
        sor3_w16(object + 0x16u, (uint16_t)(sor3_r16(object + 0x16u) - 1u));
        if (sor3_r16(object + 0x16u) == 0u) {
            sor3_w16(object + 0x18u, (uint16_t)(sor3_r16(object + 0x18u) - 1u));
            next = sor3_r16(object + 0x18u) != 0u;
            first = !next;
        }
    }
    if (first) {
        const uint32_t kind = (uint32_t)(int32_t)(int16_t)((sor3_r16(object + 0x0Cu) & 0xFFFEu) * 2u);
        uint32_t list = sor3_be32(sor3_data(SOR3_ED(k_animations) + kind, 4u));
        sor3_w16(object + 0x10u, (uint16_t)wanted);
        list += (uint32_t)(int32_t)(int16_t)wanted;
        list += (uint32_t)(int32_t)(int16_t)sor3_be16(sor3_data(list, 2u));
        sor3_w32(object + 0x12u, list);
        sor3_w16(object + 0x18u, sor3_be16(sor3_data(list, 2u)));
        sor3_w16(object + 0x1Au, 2u);
    } else if (next) {
        sor3_w16(object + 0x1Au, (uint16_t)(sor3_r16(object + 0x1Au) + 8u));
    }
    if (first || next) {
        const uint32_t place = sor3_r16(object + 0x1Au);
        const uint32_t at = sor3_r32(object + 0x12u) + (uint32_t)(int32_t)(int16_t)place;
        const uint8_t *const step = sor3_data(at, 8u);
        sor3_w16(object + 0x1Cu, (uint16_t)place);
        sor3_w16(object + 0x16u, sor3_be16(step));
        sor3_w8(object + 0x33u, step[6]);
        sor3_w8(object + 0x34u, step[7]);
        if ((object & 0xFFFFu) < 0xEA00u) sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0xFDu);
        if ((sor3_r8(object + 0x1Eu) & 0x80u) != 0u) {
            sor3_w32(object + 0x78u, at + 8u);
            sor3_w16(object + 0x1Au, (uint16_t)(sor3_r16(object + 0x1Au) + 6u));
            sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 0x20u);
            const uint8_t *const sprite = sor3_data((sor3_be32(step + 2) & ~1u) + 7u, 3u);
            const uint32_t cells = sor3_data(SOR3_ED(k_cells) + sprite[0], 1u)[0] + sprite[2];
            sor3_w16(object + 0x84u, (uint16_t)((cells & 0xFFu) << 4));
        }
    }
    if (sor3_r16(object + 0x16u) == 1u && sor3_r16(object + 0x18u) == 1u) {
        sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 0x01u);
    }
}

/* One sprite at the end of the list, if its corner is on the screen. */
static void sprite_put(uint32_t size, uint16_t cell, uint16_t x, uint16_t y) {
    if (x < 0x60u || x >= 0x1C0u || y < 0x60u || y >= 0x170u) return;
    const uint32_t count = sor3_r16(SPRITE_COUNT);
    const uint32_t to = SPRITES + (uint32_t)(int32_t)(int16_t)(uint16_t)(count << 3);
    sor3_w16(SPRITE_COUNT, (uint16_t)(count + 1u));
    sor3_w16(to, y);
    sor3_w16(to + 2u, (uint16_t)(size + count + 1u));
    sor3_w16(to + 4u, cell);
    sor3_w16(to + 6u, x);
}

/* @routine $00200A
 * The shadow under an object that is in the air, or of the three kinds that always have one. */
void sor3_shadow(uint32_t object) {
    const uint32_t flags = sor3_r8(object + 0x1Eu);
    if ((flags & 0x10u) == 0u) return;
    if ((sor3_r16(object + 0x3Cu) & 0x8000u) == 0u) {
        const uint32_t kind = sor3_r16(object + 0x0Cu);
        if (kind != 0x18u && kind != 0x44u && kind != 0x46u) return;
    }
    if ((sor3_r8(object + 0x5Au) & 0x10u) != 0u || sor3_r16(SPRITE_COUNT) >= 0x4Fu) return;
    uint16_t x = (uint16_t)(sor3_r16(object + 2u) + 0x70u);
    uint16_t y = (uint16_t)(sor3_r16(object + PLACE_Y) + 0x7Au);
    if ((flags & 4u) != 0u) {
        x = (uint16_t)(x - sor3_r16(CAMERA_X));
        y = (uint16_t)(y - sor3_r16(CAMERA_Y));
    }
    sprite_put(0x0C00u, (uint16_t)(0x05F6u | (sor3_r8(object + LOOK) & 0x80u) << 8), x, y);
}

/* For each even step of a mark its cell, and its size over its width. */
SOR3_ADDR(k_mark_cells, 0x0020B0, 0x003082, 0x0020B0);
SOR3_ADDR(k_mark_sizes, 0x0020CA, 0x00309C, 0x0020CA);

/* @routine $0020E4
 * The mark that an object carries for a time: steps $0C to $15 lie at its feet, the others at a
 * place of their own. Only marks with a step under `below` are drawn and run down in this pass. */
void sor3_mark(uint32_t object, uint16_t below) {
    if ((sor3_r8(object + 0x58u) & 8u) != 0u && sor3_r16(SPRITE_COUNT) != 0x50u) {
        const uint32_t step = sor3_r8(object + 0x62u);
        const uint32_t entry = step & 0xFEu;
        if (entry >= below) return;
        const uint32_t cell = sor3_be16(sor3_data(SOR3_ED(k_mark_cells) + entry, 2u));
        const uint32_t size = sor3_be16(sor3_data(SOR3_ED(k_mark_sizes) + entry, 2u));
        uint32_t x, y;
        if (step >= 0x0Cu && step < 0x16u) {
            x = sor3_r16(object + PLACE_X) + 0x80u;
            y = sor3_r16(object + PLACE_Y) + 0x74u;
        } else {
            x = sor3_r16(object + 0x64u) - (size & 0xFFu) + 0x80u;
            y = sor3_r16(object + 0x66u) + 0x80u;
        }
        sprite_put(size & 0xFF00u, (uint16_t)(cell | (sor3_r8(object + LOOK) & 0x80u) << 8),
                   (uint16_t)(x - sor3_r16(CAMERA_X)), (uint16_t)(y - sor3_r16(CAMERA_Y)));
    }
    sor3_w8(object + 0x62u, (uint8_t)(sor3_r8(object + 0x62u) - 1u));
    sor3_w8(object + 0x63u, (uint8_t)(sor3_r8(object + 0x63u) - 1u));
    if ((sor3_r8(object + 0x63u) & 0x80u) != 0u) sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0xF7u);
}

/* @routine $002686
 * True for a player in the game whose start button is new. */
bool sor3_pause_asked(uint32_t pad_new, uint32_t player) {
    return sor3_r16(player) < 0x5Au && (sor3_r8(pad_new) & 0x80u) != 0u;
}

/* A speed for each strength, from 1. */
SOR3_ADDR(k_speeds, 0x0026F6, 0x00367C, 0x0026F6);

/* @routine $002698
 * Push those who stand on the ground to the side. */
void sor3_push_players(void) {
    if (sor3_r32(0xFFFB02) != 2u) return;
    const uint32_t strength = sor3_r8(0xFF8815);
    if (strength == 0u) return;
    uint32_t speed = sor3_be32(sor3_data(SOR3_ED(k_speeds) + 4u * strength, 4u));
    if (sor3_r8(0xFF8814) == 0u) speed = 0u - speed;
    for (uint32_t object = 0xFFDF00; object < 0xFFE700; object += 0x100u) {
        if (sor3_r16(object) == 0u || (sor3_r16(object + 0x3Cu) & 0x8000u) == 0u) continue;
        if (sor3_r16(object + 0x0Cu) == 0x16u) continue;
        if ((sor3_r8(object + 0x5Bu) & 0x20u) != 0u || (sor3_r8(object + 0x58u) & 0x30u) != 0u) continue;
        sor3_w32(object + 0x40u, sor3_r32(object + 0x40u) + speed);
    }
}

/* Two slanted strips of the floor, each as the x of its two sides at y $A0, the last strip first
 * from the end: right side, left side. */
SOR3_ADDR(k_strips, 0x0027BE, 0x00372E, 0x0027BE);

enum { BELT = 91 << 8 }; /* the speed in the belt's middle, in 1/65536 */

/* @routine $002752
 * @routine JP $0036D8
 * The floor of stage 6 (from 0) moves who stands on it: in part 2 two strips, and in part 3 a belt
 * that is faster the further one is from its middle, and off whose edge one falls. */
void sor3_floor_edge(uint32_t object) {
    if ((sor3_r8(object + 0x58u) & 0x30u) != 0u || sor3_r16(object + 0x3Cu) != 0u) return;
    if (sor3_edition != SOR3_JP && (object & 0xFFFFu) <= 0xE000u) {
        const uint32_t state = sor3_r16(object);
        if (state == 0x1Eu || state == 0x20u) return;
    }
    const uint32_t x = sor3_r16(object + PLACE_X), y = sor3_r16(object + PLACE_Y);
    if (sor3_r16(0xFFFB02) != 3u) {
        const uint8_t *const sides = sor3_data(SOR3_ED(k_strips), 8u);
        const uint32_t slant = 2u * (y - 0xA0u);
        for (uint32_t i = 8u; i != 0u; i -= 4u) {
            if ((int16_t)(uint16_t)(slant + sor3_be16(sides + i - 2u)) <= (int16_t)(uint16_t)x) return;
            if ((int16_t)(uint16_t)(slant + sor3_be16(sides + i - 4u)) <= (int16_t)(uint16_t)x) {
                sor3_w32(object + 0x50u, 0u - sor3_r32(0xFF88A8));
                return;
            }
        }
        return;
    }
    if (sor3_r16(0xFF8850) == 0u) return;
    uint32_t down = 0xFFFFA500u, aside;
    if (x < 0x80u) {
        if ((uint16_t)(0x118u - y) >= x) return;
        aside = BELT;
    } else if (x >= 0x180u) {
        if ((uint16_t)(y + 0xE8u) < x) return;
        aside = 0u - BELT;
    } else {
        down = 0xFFFF8000u;
        aside = x < 0x100u ? (uint32_t)BELT >> ((x - 0x80u) >> 4) : 0u - ((uint32_t)BELT >> ((0x180u - x) >> 4));
    }
    sor3_w32(object + 0x54u, down);
    sor3_w32(object + 0x50u, aside);
    if (y >= 0xA6u || sor3_r16(object + 0x5Cu) != 0u || (sor3_r8(object + 0x58u) & 0x80u) == 0u) return;
    sor3_w8(object + 0xCBu, 1u);
    sor3_w16(object + 0x36u, 0x0Au);
    sor3_w16(object + 0x60u, (uint16_t)object);
    sor3_w8(object + 0x58u, (uint8_t)((sor3_r8(object + 0x58u) & 0xFEu) | 0x44u | (sor3_r8(object + 0x0Fu) & 1u)));
}

/* @routine $002DCE
 * The two players for a scene: +$58 is cleared and +$5C becomes 2 in both. `players` has a bit for
 * each who plays. Returns player 1 if it does, else player 2; the caller takes the other one as
 * the second, and if that is player 2 with a state under $5A, bit 0 of +$FC is set there. */
uint32_t sor3_first_player(uint32_t players) {
    const uint32_t first = 0xFFFFDF00u, second = 0xFFFFE000u;
    sor3_w8(first + 0x58u, 0u);
    sor3_w8(second + 0x58u, 0u);
    const bool plays = (players & 1u) != 0u;
    if (plays && sor3_r16(second) < 0x5Au) sor3_w8(second + 0xFCu, sor3_r8(second + 0xFCu) | 1u);
    sor3_w16(first + 0x5Cu, 2u);
    sor3_w16(second + 0x5Cu, 2u);
    return plays ? first : second;
}
