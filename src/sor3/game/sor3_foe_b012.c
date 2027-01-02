/* A fighter of the lone kind ($01FE3C), what bosses look at, and two transfers. +$0E is an
 * object's frame (bit 0: looks right), +$1E flags of its picture, +$3C its height, +$40 and
 * +$44 its place, +$48 and +$4C its speed, +$58 flags of a hold, +$D8 whom it is after. */
#include "sor3_b012.h"

static void frame(uint32_t object, uint16_t which) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | which);
}

static uint16_t distance(uint16_t a, uint16_t b) {
    const uint16_t d = (uint16_t)(a - b);
    return (d & 0x8000u) != 0u ? (uint16_t)(0u - d) : d;
}

/* @routine $01FDEA
 * The first time, the five enemies of the stage get up again. */
void sor3_foes_end_1fdea(uint32_t object) {
    if (sor3_r16(object + 0x0Cu) != 0x44u) return;
    const uint8_t flags = sor3_r8(object + 0x9Du);
    sor3_w8(object + 0x9Du, flags | 1u);
    if ((flags & 1u) != 0u) return;
    for (uint32_t foe = 0xFFE200u; foe < 0xFFE700u; foe += 0x100u) {
        if (sor3_r16(foe) == 0u) continue;
        sor3_w16(foe, 2u);
        frame(foe, 0u);
        sor3_w16(foe + 0xCEu, 0u);
        sor3_w16(foe + 0xD0u, 0u);
        sor3_w8(foe + 0x1Eu, sor3_r8(foe + 0x1Eu) | 0x10u);
    }
}

/* 32 bytes for each strength from 0 to 9. */
SOR3_ADDR(k_strengths, 0x01FF68, 0x020CD4, 0x01FF68);

/* @routine $01FF44 */
void sor3_foe_strength_1ff44(uint32_t object) {
    const uint32_t which = sor3_r8(object + 0xDFu);
    const uint8_t *from = sor3_data(SOR3_ED(k_strengths) + 32u * (which > 9u ? 9u : which), 32u);
    for (uint32_t i = 0u; i < 32u; i++) sor3_w8(object + 0xE0u + i, from[i]);
}

/* @routine $02010C
 * Look where it goes. */
void sor3_foe_face_way_2010c(uint32_t object) {
    const bool right = (sor3_r8(object + 0x48u) & 0x80u) == 0u;
    sor3_w8(object + 0x0Fu, (uint8_t)((sor3_r8(object + 0x0Fu) & 0xFEu) | right));
}

/* @routine $020150
 * At less than 8 from a place, be there and turn round from above or below the middle. */
unsigned sor3_foe_arrived_20150(uint32_t object, uint32_t x, uint32_t y) {
    if (distance(sor3_r16(object + 0x40u), (uint16_t)(x >> 16)) >= 8u) return 0u;
    if (distance(sor3_r16(object + 0x44u), (uint16_t)(y >> 16)) >= 8u) return 0u;
    const bool far = (y >> 16) < 0xC0u;
    const uint32_t side = far ? 0xFFF80000u : 8u << 16;
    const uint32_t down = far ? 1u << 16 : 0xFFFF0000u;
    sor3_w8(object + 0xCEu, 1u);
    sor3_w32(object + 0x40u, x);
    sor3_w32(object + 0x44u, y);
    sor3_w32(object + 0x4Cu, down);
    sor3_w32(object + 0x90u, far ? 16u << 10 : 0xFFFFC000u);
    sor3_w32(object + 0x48u, side);
    sor3_w32(object + 0x50u, side);
    sor3_w32(object + 0x54u, down);
    sor3_w8(object + 0x94u, 0u);
    return 1u;
}

/* @routine $02045E */
void sor3_foe_again_2045e(uint32_t object) {
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object, 2u);
    frame(object, 0u);
}

/* @routine $02068C
 * Look at another. */
void sor3_foe_face_2068c(uint32_t object, uint32_t other) {
    const bool right = (int16_t)sor3_r16(object + 0x40u) <= (int16_t)sor3_r16(other + 0x40u);
    sor3_w8(object + 0x0Fu, (uint8_t)((sor3_r8(object + 0x0Fu) & 0xFEu) | right));
}

/* @routine $020948
 * Take hold of another that is within $10 both ways, from behind if it looks the same way. */
void sor3_foe_grab_20948(uint32_t object, uint32_t other) {
    if ((uint16_t)(sor3_r16(other + 0x40u) - sor3_r16(object + 0x40u) + 0x10u) >= 0x20u) return;
    if ((uint16_t)(sor3_r16(other + 0x44u) - sor3_r16(object + 0x44u) + 0x10u) >= 0x20u) return;
    sor3_w32(object + 0x3Cu, 0xFFC80000u);
    const uint8_t way = sor3_r8(other + 0x0Fu) & 1u;
    sor3_w8(object + 0x0Fu, (uint8_t)((sor3_r8(object + 0x0Fu) & 0xFEu) | way));
    sor3_w16(object + 0x60u, 0u);
    sor3_w16(object + 0x5Eu, (uint16_t)other);
    sor3_w16(other + 0x5Eu, 0u);
    sor3_w16(other + 0x60u, (uint16_t)object);
    sor3_w8(object + 0x58u, (uint8_t)((sor3_r8(object + 0x58u) & 0xCEu) | 0x20u));
    sor3_w8(other + 0x58u, (uint8_t)((sor3_r8(other + 0x58u) & 0xCEu) | 0x10u | (way ^ 1u)));
    frame(other, 0x0Cu);
    sor3_w16(other, 0x0Cu);
}

/* @routine $020C1C
 * When the picture's steps are through, the slot is free. */
void sor3_foe_gone_20c1c(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    sor3_w8(object + 0x59u, 0u);
    sor3_w16(object, 0u);
    sor3_w8(object + 0x58u, 0u);
    sor3_w8(object + 0x1Eu, 0u);
}

/* @routine $020EDE */
void sor3_foe_leap_20ede(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    sor3_w16(object, 0x4Cu);
    frame(object, 0u);
    sor3_w32(object + 0x3Cu, 0xFFF00000u);
    sor3_w8(object + 0x99u, 0u);
    sor3_w8(object + 0x95u, 0u);
}

/* @routine $02103A
 * At less than $10 from a place. What is left in D1, the caller takes for the way to look. */
bool sor3_foe_near_2103a(uint32_t object, uint16_t x, uint16_t y, uint16_t *way) {
    *way = sor3_r16(object + 0x44u);
    if (distance(sor3_r16(object + 0x40u), x) >= 0x10u) return false;
    *way = distance(*way, y);
    return *way < 0x10u;
}

/* @routine $02105C
 * A free one of six slots, made empty. */
uint32_t sor3_slot_2105c(void) {
    for (uint32_t slot = 0xFFFFE700u; slot < 0xFFFFEA00u; slot += 0x80u) {
        if (sor3_r16(slot) != 0u) continue;
        sor3_w16(slot + 0x10u, 0xFFFFu);
        sor3_w32(slot + 0x50u, 0u);
        sor3_w32(slot + 0x54u, 0u);
        sor3_w32(slot + 0x38u, 0u);
        sor3_w32(slot + 0x3Cu, 0u);
        static const uint8_t k_bytes[] = {0x1E, 0x58, 0x6F, 0x5B, 0x5A, 0x89, 0x1F};
        for (uint32_t i = 0u; i < sizeof k_bytes; i++) sor3_w8(slot + k_bytes[i], 0u);
        return slot;
    }
    return 0u;
}

/* @routine $0210BC
 * Look at whom it is after. */
void sor3_face_target_210bc(uint32_t object) {
    if (sor3_r16(object + 0xD8u) == 0u) return;
    const uint32_t other = sor3_r32(object + 0xD8u);
    const uint16_t to = (uint16_t)(sor3_r16(other + 0x40u) - sor3_r16(object + 0x40u));
    sor3_face_way_210f2(object, (to & 0x8000u) == 0u);
}

/* @routine $0210F2 */
void sor3_face_way_210f2(uint32_t object, uint16_t way) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 0xFFFEu) | (way & 1u));
}

/* A word of the cartridge or of work RAM. */
static uint16_t word_at(uint32_t at) {
    return (at & 0xE00000u) == 0xE00000u ? sor3_r16(at) : sor3_be16(sor3_data(at, 2u));
}

/* @routine $021330
 * Fade a line of colours, but for its first, from what it was to `goal` in eight steps. */
bool sor3_fade_21330(uint32_t goal, uint32_t colours, uint8_t wait) {
    enum { WAIT = 0xFFF50B, DONE = 0xFFF50C, CHANGED = 0xFFF500, BEFORE = 0xFFF626 };
    if (sor3_r8(DONE) == 8u) return true;
    const uint8_t left = (uint8_t)(sor3_r8(WAIT) - 1u);
    sor3_w8(WAIT, (left & 0x80u) != 0u ? wait : left);
    if ((left & 0x80u) == 0u) return false;
    const uint32_t step = sor3_r8(DONE) + 1u;
    if (step == 1u) {
        for (uint32_t i = 0u; i < 60u; i += 4u) sor3_w32(BEFORE + i, sor3_r32(colours + 2u + i));
    }
    for (uint32_t i = 0u; i < 30u; i += 2u) {
        const uint16_t from = sor3_r16(BEFORE + i), to = word_at(goal + 2u + i);
        uint16_t colour = 0u;
        for (uint32_t shift = 0u; shift < 12u; shift += 4u) {
            const uint32_t a = from >> shift & 15u, b = to >> shift & 15u;
            const uint32_t way = (b < a ? a - b : b - a) * step >> 3 & 0xFFFEu;
            colour |= (uint16_t)((b < a ? a - way : a + way) << shift);
        }
        sor3_w16(colours + 2u + i, colour);
    }
    sor3_w8(CHANGED, 1u);
    sor3_w8(DONE, (uint8_t)step);
    return false;
}

/* @routine $0213DA
 * So many quarters of a speed. */
int32_t sor3_speed_quarters_213da(int32_t speed, uint16_t less_one) {
    return (int32_t)((uint32_t)(speed >> 2) * (less_one + 1u));
}

/* Tiles that go to video RAM in two pieces: frames left, the words of each piece, where the
 * tiles are and where they go, and the commands for the VDP. */
enum { PIECES = 0xFFF644, WORDS = 0xFFF646, TILES = 0xFFF648, TO = 0xFFF64C, LAST_WORDS = 0xFFF64E, COMMANDS = 0xFFF650 };
enum { LAST_COMMAND = 0xFFF700 }; /* the command that starts a transfer lies in work RAM */
#define Z80_BUS 0xA11100u

static void start(uint32_t command) {
    sor3_w32(LAST_COMMAND, command);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_r16(LAST_COMMAND), 2u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_r16(LAST_COMMAND + 2), 2u);
}

/* @routine $0214C4 */
void sor3_strip_send_214c4(void) {
    const uint16_t left = sor3_r16(PIECES);
    if (left == 0u) return;
    sor3_w16(PIECES, (uint16_t)(left - 1u));
    sor3_dev_write(Z80_BUS, 0x100u, 2u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_r32(COMMANDS), 4u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_r32(COMMANDS + 4), 4u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_r16(COMMANDS + 8), 2u);
    start(sor3_r32(COMMANDS + 10));
    sor3_dev_write(Z80_BUS, 0u, 2u);
}

/* @routine $0214FC
 * The commands for the next piece. */
void sor3_strip_next_214fc(void) {
    const uint16_t left = sor3_r16(PIECES);
    if (left == 0u) return;
    const uint16_t bytes = sor3_r16(left == 1u ? LAST_WORDS : WORDS);
    const uint32_t from = sor3_r32(TILES), half = (from | 0xFF0000u) >> 1;
    const uint16_t to = sor3_r16(TO);
    sor3_w16(COMMANDS, (uint16_t)(0x93u << 8 | (bytes >> 1 & 0xFFu)));
    sor3_w16(COMMANDS + 2, (uint16_t)(0x94u << 8 | bytes >> 9));
    sor3_w32(TILES, from + bytes);
    sor3_w16(COMMANDS + 4, (uint16_t)(0x95u << 8 | (half & 0xFFu)));
    sor3_w16(COMMANDS + 6, (uint16_t)(0x96u << 8 | (half >> 8 & 0xFFu)));
    sor3_w16(COMMANDS + 8, 0x977Fu);
    sor3_w16(TO, (uint16_t)(to + bytes));
    sor3_w16(COMMANDS + 10, (uint16_t)((to & 0x3FFFu) | 0x4000u));
    sor3_w16(COMMANDS + 12, (uint16_t)(to >> 14 | 0x80u));
}

/* @routine $021572 */
void sor3_object_end_21572(uint32_t object) {
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
    sor3_w8(object + 0x5Bu, 0u);
    sor3_w8(object + 0x6Fu, 0u);
    sor3_w8(object + 0x5Au, 0u);
    sor3_w8(object + 0x58u, 0u);
}

/* For each stage the distance to its list: a byte for each scene, where the floor begins. */
SOR3_ADDR(k_floors, 0x0215C4, 0x022330, 0x0215C4);

/* @routine $02158C */
bool sor3_off_floor_2158c(uint16_t y, uint16_t *border) {
    enum { SCENE = 0xFFFB02, STAGE = 0xFFFB04, FLOOR_END = 0xE0 };
    const uint32_t floors = SOR3_ED(k_floors);
    const uint16_t stage = (uint16_t)(2u * sor3_r16(STAGE));
    const uint16_t list = sor3_be16(sor3_data(floors + (uint32_t)(int32_t)(int16_t)stage, 2u));
    const uint32_t scene = (uint32_t)(int32_t)(int16_t)sor3_r16(SCENE);
    *border = *sor3_data(floors + (uint32_t)(int32_t)(int16_t)list + scene, 1u);
    if ((int16_t)y < (int16_t)*border) return true;
    *border = FLOOR_END;
    return y > FLOOR_END;
}

/* The picture of a burst. */
static void burst(uint32_t object, uint16_t state, uint16_t nearer) {
    sor3_w16(object, state);
    sor3_w16(object + 0x0Cu, 0x9Eu);
    sor3_w16(object + 0x0Au, 0x85ABu);
    sor3_w8(object + 0x1Eu, (uint8_t)((sor3_r8(object + 0x1Eu) | 0x14u) & 0x7Fu));
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) | 0x80u);
    sor3_w16(object + 0x44u, (uint16_t)(sor3_r16(object + 0x44u) + nearer));
    sor3_w16(object + 0x0Eu, 6u);
    sor3_w16(object + 0x10u, 0xFFFFu);
}

/* @routine $02162C */
void sor3_hit_wall_2162c(uint32_t object) {
    burst(object, 4u, 1u);
    sor3_w32(object + 0x48u, 0u);
    sor3_w32(object + 0x4Cu, 0u);
}

/* @routine $0218E8 */
void sor3_burst_218e8(uint32_t object) {
    burst(object, 0x0Eu, 8u);
    sor3_w16(object + 0x3Cu, (uint16_t)(sor3_r16(object + 0x3Cu) - 8u));
    sor3_w16(object + 0x68u, 0u);
}

/* @routine $02199C
 * Send the cells of the object at $F66E if they are new, and wait for the end. */
void sor3_cells_send_2199c(void) {
    enum { WHOSE = 0xFFF66E, TO_CELLS = 0xFFF724 };
    const uint32_t object = sor3_r16_address(WHOSE);
    if (object == 0u) return;
    const uint8_t flags = sor3_r8(object + 0x1Eu);
    sor3_w8(object + 0x1Eu, flags & 0xDFu);
    if ((flags & 0x20u) == 0u) return;
    const uint8_t *from = sor3_data(sor3_r32(object + 0x78u), 6u);
    sor3_dev_write(Z80_BUS, 0x100u, 2u);
    sor3_dev_write(SOR3_VDP_CTRL, 0x94029390u, 4u); /* $290 words */
    sor3_dev_write(SOR3_VDP_CTRL, sor3_be32(from), 4u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_be16(from + 4), 2u);
    start(sor3_r32(TO_CELLS));
    while ((sor3_dev_read(SOR3_VDP_CTRL, 2u) & 2u) != 0u) { }
    sor3_dev_write(Z80_BUS, 0u, 2u);
}

/* @routine $0219F4 */
bool sor3_target_219f4(uint32_t object, sor3_seen_t *seen) {
    const uint32_t other = sor3_r32(object + 0xD8u);
    if (other != 0u) {
        seen->who = other;
        if (sor3_r16(other) < 0x58u) {
            if (sor3_look_21a64(object, other, seen)) return true;
        } else {
            seen->apart = sor3_r16(other);
            seen->way = 15u;
        }
    }
    sor3_w16(object + 0xDCu, 0u);
    sor3_w32(object + 0xD8u, 0u);
    return false;
}

/* @routine $021A64 */
bool sor3_look_21a64(uint32_t object, uint32_t other, sor3_seen_t *seen) {
    seen->way = 15u;
    seen->apart = sor3_r16(other);
    if (seen->apart == 0u) return false;
    const uint16_t x = (uint16_t)(sor3_r16(other + 0x40u) - sor3_r16(object + 0x40u));
    const uint16_t y = (uint16_t)(sor3_r16(other + 0x44u) - sor3_r16(object + 0x44u));
    seen->x = distance(x, 0u);
    seen->y = distance(y, 0u);
    seen->apart = (uint16_t)(seen->x + seen->y);
    const uint32_t ways = (uint32_t)sor3_r16(other + 0x0Eu) ^ sor3_r16(object + 0x0Eu);
    seen->way = (uint16_t)((ways & 1u) << 2 | (y < 0x8000u) << 1 | (x < 0x8000u));
    return true;
}
