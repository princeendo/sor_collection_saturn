/* Points for a hit, the six-button pad, things that lie or break, and states of the boss whose
 * picture comes in two halves. +$0C is an object's kind, +$0E its frame (bit 0: looks right),
 * +$3C its height, +$40 and +$44 its place, +$60 who struck it, +$80 a player's points. */
#include "sor3_b026.h"
#include "sor3_b003.h"
#include "sor3_b004.h"
#include "sor3_b007.h"
#include "sor3_b008.h"
#include "sor3_b009.h"
#include "sor3_b012.h"

/* A word for each kind of fighter: how far behind this table its list of points lies, a word for
 * each frame from $4A on. */
SOR3_ADDR(k_hit_points, 0x011356, 0x011578, 0x011356);

/* @routine $011302
 * Points for a blow to the player in +$5E, and if he gets none to the one in +$60. */
void sor3_points_struck_11302(uint32_t object) {
    const uint32_t first = sor3_r16_address(object + 0x5Eu), second = sor3_r16_address(object + 0x60u);
    if (first != 0u && sor3_points_by_11318(first)) return;
    if (second != 0u) (void)sor3_points_by_11318(second);
}

/* @routine $011318 */
bool sor3_points_by_11318(uint32_t player) {
    if (player > 0xFFFFE000u) return false;
    const uint32_t kind = (uint32_t)(int16_t)sor3_r16(player + 0x0Cu);
    const uint32_t list = SOR3_ED(k_hit_points) + (uint32_t)(int16_t)sor3_be16(sor3_data(SOR3_ED(k_hit_points) + kind, 2u));
    const uint32_t frame = sor3_r16(player + 0x0Eu) & ~1u;
    if (frame < 0x4Au) return false;
    const uint32_t place = (uint32_t)(int16_t)(uint16_t)(frame - 0x4Au);
    sor3_points_add(player, sor3_be16(sor3_data(list + place, 2u)));
    return true;
}

/* @routine $011890 */
void sor3_points_add(uint32_t player, uint32_t points) {
    sor3_w32(player + 0x80u, sor3_r32(player + 0x80u) + points);
    sor3_w8(player + 0x86u, sor3_r8(player + 0x86u) | 1u);
    sor3_points_life(player);
}

/* A pad's six bytes: its type, and from 2 on a word each for what is held and newly pressed. */
enum { PAD_1 = 0xFFFF24, PAD_2 = 0xFFFF2A, SIX_BUTTONS = 3 };

/* @routine $011938
 * Add a six-button pad's buttons to the two bytes of the usual one. */
void sor3_pad_11938(uint32_t to, uint32_t pad) {
    if (sor3_r8(pad) != SIX_BUTTONS) return;
    sor3_buttons_11948(to, pad + 2u);
    sor3_buttons_11948(to + 1u, pad + 4u);
}

/* @routine $01199A
 * A player's buttons, held in the high byte and new in the low one; `held` if his pad has not six. */
uint16_t sor3_pad_1199a(uint32_t player, uint16_t held) {
    const uint32_t pad = (player & 0xFFFFu) == 0xDF00u ? PAD_1 : PAD_2;
    if (sor3_r8(pad) != SIX_BUTTONS) return held;
    return (uint16_t)(sor3_buttons_119ba(pad + 2u) << 8 | sor3_buttons_119ba(pad + 4u));
}

enum { PART = 0xFFFB02, CAMERA = 0xFFF710 };

/* @routine $011A04
 * A thing that lies there. What the picture has left behind is taken away, but for the part 5. */
void sor3_thing_11a04(uint32_t object) {
    sor3_w16(object + 0x0Eu, 0u);
    if (sor3_r32(PART) != 5u &&
        (int16_t)(uint16_t)(sor3_r16(CAMERA) - 0x40u) > (int16_t)sor3_r16(object + 0x40u)) {
        sor3_thing_free_11dea(object);
        return;
    }
    void (*const k_states[3])(uint32_t) = {sor3_animate, sor3_thing_start_11e8a, sor3_thing_11dfc};
    k_states[sor3_index(0x011A2Cu, sor3_r16(object), 2u, 3u)](object);
    sor3_animate(object);
}

/* @routine $011C16
 * Stop a thing; in the part 4 it is gone if it fell where nobody can reach it. */
void sor3_thing_still_11c16(uint32_t object) {
    const uint16_t x = sor3_r16(object + 0x40u);
    if (sor3_r32(PART) == 4u && x >= 0x110u && x < 0x160u && sor3_r16(object + 0x44u) >= 0xC8u) {
        sor3_thing_free_11dea(object);
        return;
    }
    sor3_w32(object + 0x38u, 0u);
    sor3_w32(object + 0x3Cu, 0u);
}

/* @routine $011E48
 * As $011E8A. */
void sor3_thing_start_11e48(uint32_t thing) { sor3_thing_start_11e8a(thing); }

/* A byte for each kind from $6A on: the number of the sound when it breaks. */
SOR3_ADDR(k_break_sounds, 0x0120D6, 0x0121F6, 0x0120D6);

/* @routine $01209C
 * Break a thing that was struck. `request` is the sound that it asked for. */
unsigned sor3_thing_break_1209c(uint32_t object, uint32_t *request) {
    const uint8_t flags = sor3_r8(object + 0x5Au);
    sor3_w8(object + 0x5Au, flags & 0xDFu);
    if ((flags & 0x20u) == 0u) return 1u;
    const uint32_t kind = sor3_r16(object + 0x0Cu);
    *request = 0x10600300u | *sor3_data(SOR3_ED(k_break_sounds) + kind / 2u - 0x6Au / 2u, 1u);
    sor3_sound_queue(*request);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0x7Fu);
    sor3_w16(object, (uint16_t)(sor3_r16(object) + 2u));
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 2u);
    return 0u;
}

/* @routine $01221A
 * A piece that flies off: as $012240, and on to the next state. */
void sor3_piece_part_1221a(uint32_t object) {
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    sor3_w8(object + 0x5Bu, sor3_r8(object + 0x5Bu) | 0x40u);
    sor3_w16(object + 0x30u, 8u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w16(object + 0x6Au, 4u);
    sor3_w16(object, (uint16_t)(sor3_r16(object) + 2u));
    sor3_piece_start_12240(object);
}

/* How far the two halves of his picture are (0, 2 or 4), and how many steps are done. */
enum { HALVES = 0xFFACFC, HALVES_STEPS = 0xFFACFE, HALVES_TILES = 0xFF5800, HALVES_SIZE = 0xA00 };
/* His frame record meanwhile. */
SOR3_ADDR(k_halves_look, 0x015216, 0x016068, 0x015216);

/* @routine $01521C
 * The boss comes together from two halves. */
void sor3_foe_1521c(uint32_t object) {
    switch (sor3_index(0x015224u, sor3_r16(HALVES), 2u, 3u)) {
    case 0u:
        for (uint32_t i = 0u; i < HALVES_SIZE; i += 4u) sor3_w32(HALVES_TILES + i, 0u);
        sor3_w16(HALVES, (uint16_t)(sor3_r16(HALVES) + 2u));
        sor3_w32(object + 0x78u, SOR3_ED(k_halves_look));
        return;
    case 1u:
        sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 0x30u);
        sor3_w16(object + 0x16u, (uint16_t)(sor3_r16(object + 0x16u) + 1u));
        if (!sor3_tiles_together_16bfc()) return;
        sor3_w16(HALVES, (uint16_t)(sor3_r16(HALVES) + 2u));
        sor3_w16(object + 0xD0u, 8u);
        return;
    default:
        sor3_w16(object + 0xD0u, (uint16_t)(sor3_r16(object + 0xD0u) - 1u));
        if ((sor3_r16(object + 0xD0u) & 0x8000u) == 0u) return;
        sor3_w16(HALVES, 0u);
        sor3_w16(HALVES_STEPS, 0u);
        sor3_foe_walk_14af8(object);
        sor3_w16(object + 0xCEu, 0x10u);
        sor3_w16(object + 0xC4u, 0x168u);
        return;
    }
}

/* @routine $0154B4
 * Each frame after +$D4 has run out +$48 grows by +$C8 and is his speed with +$4C; +$D0 counts
 * these frames. */
void sor3_foe_154b4(uint32_t object) {
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xDFu);
    sor3_w16(object + 0xD4u, (uint16_t)(sor3_r16(object + 0xD4u) - 1u));
    if ((sor3_r16(object + 0xD4u) & 0x8000u) == 0u) return;
    sor3_w16(object + 0xD4u, 0u);
    sor3_w32(object + 0x54u, sor3_r32(object + 0x4Cu));
    const uint32_t speed = sor3_r32(object + 0x48u) + sor3_r32(object + 0xC8u);
    sor3_w32(object + 0x50u, speed);
    sor3_w32(object + 0x48u, speed);
    sor3_w16(object + 0xD0u, (uint16_t)(sor3_r16(object + 0xD0u) - 1u));
    if ((sor3_r16(object + 0xD0u) & 0x8000u) == 0u) return;
    sor3_w16(object + 0xD0u, 0u);
    if ((sor3_r8(object + 0xC6u) & 0x80u) != 0u) {
        sor3_w16(object, 0x3Eu);
        return;
    }
    sor3_sound_queue(0x353u);
    sor3_w16(object, 0x3Cu);
}

/* @routine $01551E
 * One whose +$BB is 2 goes, and counts one up in the +$BB of the one at +$B2. */
void sor3_foe_1551e(uint32_t object) {
    if (sor3_r8(object + 0xBBu) != 2u) return;
    const uint32_t first = sor3_r16_address(object + 0xB2u);
    sor3_w8(first + 0xBBu, (uint8_t)(sor3_r8(first + 0xBBu) + 1u));
    sor3_object_end_21572(object);
}

/* @routine $015536 */
void sor3_foe_15536(uint32_t object) {
    sor3_w16(object + 0xD0u, (uint16_t)(sor3_r16(object + 0xD0u) - 1u));
    if ((sor3_r16(object + 0xD0u) & 0x8000u) == 0u) return;
    sor3_w16(object + 0x30u, 4u);
    sor3_foe_walk_14af8(object);
}

/* @routine $01574E */
void sor3_foe_1574e(uint32_t object) {
    if (!sor3_foe_fall_165a6(object)) return;
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) & 0x6Fu);
    sor3_foe_walk_14af8(object);
}

/* @routine $015A8A
 * His colours come back; then he goes on. */
void sor3_foe_15a8a(uint32_t object) {
    enum { HIS_COLOURS = 0xFFFAA0, COLOURS = 0xFFFA20 };
    if (!sor3_fade_21330(HIS_COLOURS, COLOURS, 2u)) return;
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xFDu);
    sor3_w8(object + 0xBAu, 0u);
    sor3_foe_walk_14af8(object);
}
