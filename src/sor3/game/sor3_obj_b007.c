/* Edges of the ground, and things that lie, are carried or fall. +$0A is an object's first
 * tile with its flags, +$0C its kind, +$0E its frame (bit 0: looks right), +$3C its height,
 * +$40 and +$44 its place, +$70 what it carries or who carries it. */
#include "sor3_b007.h"

enum { STAGE = 0xFFFB04, PART = 0xFFFB02 };

/* Whether a place is beyond an edge's line and between its ends. An end can be slanted: the
 * left one by 2 to the left for each line of depth, the right one by 1 to the right. If true,
 * `ends` holds the two at that depth. */
static bool beyond(uint32_t line, uint16_t x, uint16_t y, uint16_t ends[2]) {
    const uint8_t *const edge = sor3_data(line, 8u);
    const uint16_t from = sor3_be16(edge);
    if (from >= y) return false;
    const uint16_t depth = (uint16_t)(y - from);
    uint16_t left = sor3_be16(edge + 2);
    if (edge[6] == 2u) left = (uint16_t)(left - 2u * depth);
    if (left >= x) return false;
    uint16_t right = sor3_be16(edge + 4);
    if (edge[7] == 1u) right = (uint16_t)(right + depth);
    ends[0] = left;
    ends[1] = right;
    return right >= x;
}

/* @routine $010FF0 */
bool sor3_edge_10ff0(uint32_t object, uint32_t line, uint16_t ends[2]) {
    return beyond(line, sor3_r16(object + 0x40u), sor3_r16(object + 0x44u), ends);
}

/* @routine $0110A6 */
unsigned sor3_edge_110a6(uint32_t line, uint16_t x, uint16_t y) {
    uint16_t ends[2];
    return beyond(line, x, y, ends) ? 1u : 0u;
}

/* What decides in each part of each stage whether an object is drawn behind the front plane. */
enum { KEEP, IN_FRONT, IN_AIR, FROM_A8, BY_PICTURE, FROM_D0, FROM_X };
static const uint8_t k_rules[8][8] = {
    {KEEP, FROM_X, KEEP},
    {KEEP, KEEP, IN_FRONT},
    {KEEP, FROM_A8, IN_FRONT},
    {BY_PICTURE, FROM_D0, IN_FRONT},
    {KEEP, KEEP, KEEP, KEEP, KEEP, KEEP, IN_FRONT, IN_FRONT},
    {IN_FRONT, KEEP, KEEP, KEEP, IN_AIR, KEEP, KEEP, KEEP},
    {IN_FRONT, KEEP, IN_FRONT, KEEP, IN_FRONT},
    {KEEP, KEEP, KEEP, KEEP},
};
static const uint8_t k_parts[8] = {3u, 3u, 3u, 3u, 8u, 8u, 5u, 4u};

/* @routine $011218
 * Draw an object before or behind the front plane (+$0A bit 7), as the stage's part wants. */
void sor3_behind_11218(uint32_t object) {
    if ((sor3_r8(object + 0x5Au) & 8u) == 0u) return;
    const uint32_t stage = sor3_index(0x01123Au, sor3_r16(STAGE), 1u, 8u);
    const uint32_t part = sor3_index(0x01123Au, sor3_r16(PART), 1u, k_parts[stage]);
    const uint16_t y = sor3_r16(object + 0x44u);
    bool front = false;
    switch (k_rules[stage][part]) {
    case KEEP: return;
    case IN_FRONT: front = true; break;
    case IN_AIR: front = sor3_r16(object + 0x3Cu) != 0u; break;
    case FROM_A8: front = y >= 0xA8u; break;
    case BY_PICTURE: {
        const uint16_t picture = sor3_r16(0xFF8850);
        if (picture == 0x10u) front = y > 0xD1u;
        else if (picture == 0x2Cu) front = y > 0xB1u;
        break;
    }
    case FROM_D0: front = y >= 0xD0u; break;
    default: front = sor3_r16(object + 0x40u) >= 0x3B0u; break; /* FROM_X */
    }
    const uint8_t tile = sor3_r8(object + 0x0Au);
    sor3_w8(object + 0x0Au, front ? tile | 0x80u : tile & 0x7Fu);
}

/* @routine $0118F6
 * Whether two objects stand about as far back: their depths overlap, each +$30 to both sides.
 * Returns how far the object's near side is before the other's far side (0 or more), or -1. One
 * caller asks whether it is 0. */
int32_t sor3_near_118f6(uint32_t object, uint32_t other) {
    const uint16_t mine = sor3_r16(object + 0x30u);
    const uint16_t its = sor3_r16(other + 0x30u);
    const uint16_t far = (uint16_t)(sor3_r16(other + 0x44u) - its);
    const int16_t over = (int16_t)(uint16_t)(mine + sor3_r16(object + 0x44u) - far);
    if (over < 0 || over > (int16_t)(uint16_t)(2u * (mine + its))) return -1;
    return over;
}

/* @routine $0119BA
 * A pad's buttons in the order of the player's byte, from a word that is set up for them. */
uint8_t sor3_buttons_119ba(uint32_t from) {
    static const uint8_t k_place[7] = {13u, 5u, 1u, 9u, 12u, 14u, 2u};
    const uint16_t held = sor3_r16(from);
    uint8_t buttons = 0u;
    for (uint32_t i = 0u; i < 7u; i++) buttons |= (uint8_t)((held >> k_place[i] & 1u) << i);
    return buttons;
}

/* @routine $011948 */
void sor3_buttons_11948(uint32_t to, uint32_t from) {
    sor3_w8(to, sor3_r8(to) | sor3_buttons_119ba(from));
}

/* @routine JP $011D5A */
void sor3_jp_still_11d5a(uint32_t object) {
    sor3_w32(object + 0x38u, 0u);
    sor3_w32(object + 0x3Cu, 0u);
}

/* @routine $011DEA
 * Free a thing's slot. */
void sor3_thing_free_11dea(uint32_t object) {
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
    sor3_w8(object + 0x58u, 0u);
    sor3_w8(object + 0x5Bu, 0u);
}

/* @routine $011DFC
 * Nothing: a thing that lies there. */
void sor3_thing_11dfc(uint32_t object) { (void)object; }

/* @routine $011DFE
 * Who carries a thing lets it fall, to the side that he looks to. */
void sor3_drop_11dfe(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0x5Bu);
    sor3_w8(object + 0x5Bu, flags & 0xFEu);
    if ((flags & 1u) == 0u) return;
    const uint32_t thing = sor3_r16_address(object + 0x70u);
    const bool right = (sor3_r8(object + 0x0Fu) & 1u) != 0u;
    sor3_w8(thing + 0x1Eu, sor3_r8(thing + 0x1Eu) | 0x10u);
    sor3_w8(thing + 0x5Bu, sor3_r8(thing + 0x5Bu) & 0xFEu);
    sor3_w16(thing, 6u);
    sor3_w32(thing + 0x4Cu, 0xFFFD0000u);
    sor3_w16(thing + 0x0Eu, right ? 0x11u : 0x10u);
    sor3_w32(thing + 0x48u, right ? 0xFFFF0000u : 0x10000u);
}

/* The force of a thing by its number, from 1 on. */
SOR3_ADDR(k_forces, 0x011E57, 0x011F77, 0x011E57);
/* The first tile of a thing by its kind, from $4E on, and the same for other tiles. */
SOR3_ADDR(k_tiles, 0x011F28, 0x012048, 0x011F28);
SOR3_ADDR(k_other_tiles, 0x011F40, 0x012060, 0x011F40);

/* @routine $011E8A
 * Make a thing that lies there ready. */
void sor3_thing_start_11e8a(uint32_t object) {
    const uint32_t number = sor3_r8(object + 0x1Fu) & 0x7Fu;
    if (number != 0u) {
        const uint8_t force = *sor3_data(SOR3_ED(k_forces) + number, 1u);
        sor3_w8(object + 0x6Cu, force);
        sor3_w8(object + 0x6Du, force);
    }
    sor3_w16(object + 0x68u, 600u);
    sor3_w16(object, 4u);
    sor3_w8(object + 0x1Eu, 0x14u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    sor3_w16(object + 0x30u, 2u);
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) | 8u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w8(object + 0x5Bu, (sor3_r8(object + 0x5Bu) & 0xFEu) | 0x80u);
    const uint16_t kind = sor3_r16(object + 0x0Cu);
    sor3_w16(object + 0x0Eu, kind < 0x58u ? 0u : 4u);
    const uint32_t tiles = sor3_r8(0xFF88EE) != 0u ? SOR3_ED(k_other_tiles) : SOR3_ED(k_tiles);
    const uint32_t place = (uint32_t)(int32_t)(int16_t)((kind - 0x4Eu) & 0xFFFEu);
    const uint16_t tile = sor3_be16(sor3_data(tiles + place, 2u));
    sor3_w16(object + 0x0Au, sor3_r8(0xFFF50D) != 0u ? tile | 0x2000u : tile);
}

/* @routine $012014
 * A thing that falls: the first time on the ground it springs up again at half its speed, the
 * second time its slot is free. */
void sor3_bounce_12014(uint32_t object) {
    const uint32_t speed = sor3_r32(object + 0x4Cu) + (17u << 10);
    sor3_w32(object + 0x4Cu, speed);
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
    sor3_w32(object + 0x3Cu, height);
    if ((height & 0x80000000u) != 0u) return;
    sor3_w32(object + 0x3Cu, 0u);
    const uint8_t times = (uint8_t)(sor3_r8(object + 0x72u) + 1u);
    sor3_w8(object + 0x72u, times);
    if (times < 2u) {
        sor3_w32(object + 0x4Cu, (uint32_t)((int32_t)(0u - speed) >> 1));
        return;
    }
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
}
