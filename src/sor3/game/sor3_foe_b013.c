/* Where a boss goes, and small questions and answers that all enemies use. +$0E is an object's
 * frame (bit 0: looks right), +$40 and +$44 its place, +$48 to +$54 its speeds, +$58 flags of
 * a hold, +$5E whom it holds, +$60 who holds it, +$6C its strength. */
#include "sor3_b013.h"

enum { VIEW_X = 0xFFF710, AT_RIM = 0xFFF515 };

static uint16_t distance(uint16_t a, uint16_t b) {
    const uint16_t d = (uint16_t)(a - b);
    return (d & 0x8000u) != 0u ? (uint16_t)(0u - d) : d;
}

static void frame(uint32_t object, uint16_t which) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | which);
}

static void look_right(uint32_t object, bool right) {
    sor3_w8(object + 0x0Fu, (uint8_t)((sor3_r8(object + 0x0Fu) & 0xFEu) | right));
}

/* @routine $021ABA */
void sor3_look_place_21aba(uint32_t object, sor3_seen_t *seen) {
    const uint16_t x = (uint16_t)(seen->x - sor3_r16(object + 0x40u));
    const uint16_t y = (uint16_t)(seen->y - sor3_r16(object + 0x44u));
    seen->x = distance(x, 0u);
    seen->y = distance(y, 0u);
    seen->apart = (uint16_t)(seen->x + seen->y);
    seen->way = (uint16_t)((y < 0x8000u) << 1 | (x < 0x8000u));
}

/* For each of 16 ways round, steps down and to the side, signed. */
SOR3_ADDR(k_ways, 0x021ADA, 0x022846, 0x021ADA);

/* One step more than the table says; none for 0. */
static uint32_t steps(int8_t n, uint32_t size) {
    return n == 0 ? 0u : (uint32_t)(n < 0 ? n - 1 : n + 1) * size;
}

/* @routine $021AFA
 * Add to both speeds: the way +$D2, and how much +$D6. */
uint32_t sor3_steer_21afa(uint32_t object) {
    const uint8_t *way = sor3_data(SOR3_ED(k_ways) + 2u * (sor3_r16(object + 0xD2u) & 15u), 2u);
    const uint32_t size = (uint32_t)((int32_t)((uint32_t)sor3_r16(object + 0xD6u) << 16) >> 6);
    const uint32_t down = steps((int8_t)way[0], size), side = steps((int8_t)way[1], size);
    sor3_w32(object + 0x54u, sor3_r32(object + 0x54u) + down);
    sor3_w32(object + 0x50u, sor3_r32(object + 0x50u) + side);
    return side;
}

/* @routine $021CA4
 * Which of 16 ways round leads to what it sees. */
uint16_t sor3_way_round_21ca4(const sor3_seen_t *seen) {
    uint32_t to;
    if (seen->y <= 2u) {
        to = 4u;
    } else if (sor3_r8(AT_RIM) != 0u) {
        const uint16_t x = (uint16_t)(seen->x - 0x10u);
        to = (x & 0x8000u) != 0u ? 0u : x <= 0x0Cu ? 1u : x <= 0x14u ? 2u : x <= 0x40u ? 3u : 4u;
    } else {
        to = seen->x <= 0x10u ? 0u : seen->y <= 0x0Cu ? 3u : seen->y <= 0x14u ? 2u : 1u;
    }
    if ((seen->way & 2u) != 0u) to = 8u - to;
    if ((seen->way & 1u) == 0u) to = (16u - to) & 15u;
    return (uint16_t)to;
}

/* @routine $021DD4 */
void sor3_rim_reached_21dd4(uint32_t object) {
    if (distance(sor3_r16(object + 0x40u), sor3_r16(0xFFF65E)) <= 4u) sor3_w8(AT_RIM, 1u);
}

/* @routine $021DEE */
void sor3_rim_left_21dee(uint32_t object) {
    if (distance(sor3_r16(object + 0x44u), sor3_r16(0xFFF660)) <= 4u) sor3_w8(AT_RIM, 0u);
}

/* @routine $021F20
 * Once, when asked to: back into the picture, $20 and $30 from its sides. */
void sor3_keep_in_view_21f20(uint32_t object) {
    enum { ASKED = 0xFFF520 };
    if (sor3_r8(ASKED) == 0u) return;
    sor3_w8(ASKED, 0u);
    const int16_t x = (int16_t)sor3_r16(object + 0x40u);
    const int16_t first = (int16_t)(sor3_r16(VIEW_X) + 0x20u), last = (int16_t)(sor3_r16(VIEW_X) + 0x110u);
    if (first >= x) {
        sor3_w16(object + 0x40u, (uint16_t)first);
    } else if (last < x) {
        sor3_w16(object + 0x40u, (uint16_t)last);
    }
}

/* @routine $021F4C
 * Out of the picture: state 7 for $3C frames, to the other side of whom it is after. */
void sor3_boss_come_back_21f4c(uint32_t object) {
    const uint16_t view = sor3_r16(VIEW_X);
    const int16_t x = (int16_t)sor3_r16(object + 0x40u);
    if ((int16_t)(view - 8u) <= x && (int16_t)(view + 0x138u) >= x) return;
    const uint32_t other = sor3_r32(object + 0xD8u);
    const bool upper = sor3_r16(other + 0x44u) <= 0xC2u;
    const bool right = (uint16_t)(view + 0xA0u) < sor3_r16(other + 0x40u);
    sor3_w16(object + 0xD4u, upper != right);
    sor3_w16(object + 0xD6u, (uint8_t)(sor3_r8(object + 0xF6u) + sor3_r8(object + 0xF7u)));
    sor3_w16(object + 0xD0u, 0x3Cu);
    sor3_w16(object + 0xCEu, 7u);
}

/* @routine $021FAE
 * A sound that waits: $F675 frames, a stop of the last one, then sound $100 + $F674. */
void sor3_sound_later_21fae(void) {
    enum { SOUND = 0xFFF674, LEFT = 0xFFF675, PLAYS = 0xFFF52B };
    if (sor3_r16(SOUND) == 0u) return;
    const uint8_t left = (uint8_t)(sor3_r8(LEFT) - 1u);
    sor3_w8(LEFT, left);
    if (left == 0u) {
        (void)sor3_sound_request(0u);
    } else if ((left & 0x80u) != 0u) {
        const uint8_t sound = sor3_r8(SOUND);
        sor3_w8(PLAYS, sound);
        (void)sor3_sound_request(0x100u + sound);
        sor3_w16(SOUND, 0u);
    }
}

static uint16_t used(uint32_t slot, uint32_t size, uint32_t count) {
    uint16_t n = 0u;
    for (uint32_t i = 0u; i < count; i++) n = (uint16_t)(n + (sor3_r16(slot + size * i) != 0u));
    return n;
}

/* @routine $0223CC */
uint16_t sor3_parts_free_223cc(void) { return (uint16_t)(13u - used(0xFFEB80u, 0x80u, 13u)); }

/* @routine $022438 */
uint16_t sor3_foes_used_22438(void) { return used(0xFFE100u, 0x100u, 6u); }

/* @routine $02249A
 * All enemies fall: those in states 2 and 4, and above $14, but for a kind and who must not. */
void sor3_foes_drop_2249a(void) {
    for (uint32_t foe = 0xFFE100u; foe < 0xFFE700u; foe += 0x100u) {
        const uint16_t state = sor3_r16(foe);
        if (state == 0u || sor3_r16(foe + 0x0Cu) == 0x14u || (sor3_r8(foe + 0xDEu) & 1u) != 0u) continue;
        if (state >= 6u && state <= 0x14u) continue;
        if ((sor3_r8(foe + 0x58u) & 0x10u) != 0u) {
            const uint32_t holder = sor3_r16_address(foe + 0x60u);
            sor3_w8(foe + 0x58u, sor3_r8(foe + 0x58u) & 0xEFu);
            sor3_w8(holder + 0x58u, sor3_r8(holder + 0x58u) & 0xDFu);
        }
        if ((sor3_r8(foe + 0x58u) & 0x20u) != 0u) {
            const uint32_t held = sor3_r16_address(foe + 0x5Eu);
            sor3_w8(foe + 0x58u, sor3_r8(foe + 0x58u) & 0xDFu);
            sor3_w8(held + 0x58u, sor3_r8(held + 0x58u) & 0xEFu);
        }
        sor3_w8(foe + 0x6Fu, sor3_r8(foe + 0x6Fu) & 0xFEu);
        sor3_w8(foe + 0x58u, sor3_r8(foe + 0x58u) & 0x3Fu);
        frame(foe, 0x14u);
        sor3_w16(foe, 0x0Au);
        sor3_w8(foe + 0x89u, 0u);
        sor3_w16(foe + 0x8Cu, 2u);
        sor3_w32(foe + 0x4Cu, 0xFFFD0000u);
    }
}

/* @routine $022536
 * @routine $022D4E
 * Look that way, but only every eighth frame. */
void sor3_face_way_slow(uint32_t object, uint16_t way) {
    if ((sor3_r8(0xFFF609) & 7u) == 0u) sor3_face_way_210f2(object, way);
}

/* @routine $022554 */
bool sor3_face_apart_22554(uint32_t object, uint32_t other) {
    return ((sor3_r8(other + 0x0Fu) ^ sor3_r8(object + 0x0Fu)) & 1u) != 0u;
}

/* @routine $022588 */
void sor3_face_other_22588(uint32_t object, uint32_t other) {
    look_right(object, sor3_r16(other + 0x40u) >= sor3_r16(object + 0x40u));
}

/* @routine $0225B4
 * Look at the middle of the picture. */
void sor3_face_middle_225b4(uint32_t object) {
    look_right(object, (int16_t)(sor3_r16(object + 0x40u) - sor3_r16(VIEW_X)) < 0xA0);
}

/* @routine $022A04
 * Look that way, and the speeds +$48 and +$4C for the way to $0C before a place: both ways
 * doubled until one has its bit 16, so below 2 for a way of less than 512 dots. Callers read the
 * speeds also from D0 and D1; `bare` gets D2 and D3, both without the way's sign, which $030582
 * reads. */
void sor3_aim_22a04(uint32_t object, uint16_t way, uint32_t x, uint32_t y, uint32_t bare[2]) {
    sor3_face_way_210f2(object, way);
    x += (way & 1u) != 0u ? 0xFFF40000u : 12u << 16;
    int32_t side = (int32_t)(x - sor3_r32(object + 0x40u)) >> 8;
    int32_t down = (int32_t)(y - sor3_r32(object + 0x44u)) >> 8;
    if (side + down == 0) side = 1 << 16;
    uint32_t a = (uint32_t)side, b = (uint32_t)down;
    uint32_t wide = side < 0 ? 0u - a : a, high = down < 0 ? 0u - b : b;
    while (((wide | high) & 1u << 16) == 0u) {
        /* 512 away or more, to a whole number of 512 dots both ways: the original
         * never comes out of this loop */
        if ((wide | high) == 0u) sor3_stop(SOR3_STOP_FAULT, 0x022A62u, 0u);
        wide <<= 1;
        high <<= 1;
        a <<= 1;
        b <<= 1;
    }
    sor3_w32(object + 0x48u, a);
    sor3_w32(object + 0x4Cu, b);
    bare[0] = wide;
    bare[1] = high;
}

/* @routine $022A82 */
bool sor3_player2_gone_22a82(void) {
    const uint16_t state = sor3_r16(0xFFE000);
    return state == 0u || state >= 0x58u;
}

/* @routine $022F30
 * Who holds it lets go, and not again for $3C frames. */
void sor3_let_go_22f30(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0x58u);
    sor3_w8(object + 0x58u, flags & 0xEFu);
    if ((flags & 0x10u) == 0u) return;
    const uint32_t holder = sor3_r16_address(object + 0x60u);
    sor3_w8(holder + 0x58u, sor3_r8(holder + 0x58u) & 0xDFu);
    sor3_w16(holder + 0x5Cu, 0x3Cu);
}

/* @routine $022F56 */
uint16_t sor3_view_x_22f56(uint32_t object) {
    return (uint16_t)(sor3_r16(object + 0x40u) - sor3_r16(VIEW_X) + 0x80u);
}

/* @routine $022FC8 */
uint16_t sor3_random_word_22fc8(void) {
    enum { SEED = 0xFFF60E };
    const uint32_t seed = sor3_r16(SEED);
    const uint16_t next = (uint16_t)(seed << 1 | ((seed >> 14 ^ seed) & 1u));
    sor3_w16(SEED, next);
    return next;
}

/* @routine $022FE0 */
bool sor3_out_of_view_22fe0(uint32_t object) {
    return (uint16_t)(sor3_r16(object + 0x40u) - sor3_r16(VIEW_X)) > 0x140u;
}

/* @routine $0230E6
 * A part starts where its object is, and looks and goes the same way. */
void sor3_part_start_230e6(uint32_t object, uint32_t part, uint32_t side, uint32_t up) {
    const bool right = (sor3_r8(object + 0x0Fu) & 1u) != 0u;
    const uint32_t x = sor3_r32(object + 0x40u), y = sor3_r32(object + 0x44u);
    sor3_w32(part + 0x40u, x);
    sor3_w32(part + 0x44u, y);
    sor3_w32(part + 2u, x);
    sor3_w32(part + 6u, y);
    sor3_w32(part + 0x38u, right ? 0u - side : side);
    sor3_w32(part + 0x3Cu, up);
    sor3_face_way_210f2(part, right);
}

/* @routine $023120 */
void sor3_part_frame_23120(uint32_t object, uint32_t part, uint16_t frame_of) {
    sor3_w16(part + 0x0Eu, (uint16_t)(frame_of + (sor3_r8(object + 0x0Fu) & 1u)));
}

/* @routine $023172
 * An item gives strength, up to +$6D, and is gone. The carry, which it always sets, is left out. */
void sor3_item_taken_23172(uint32_t object, uint16_t more, uint32_t item) {
    const uint8_t most = sor3_r8(object + 0x6Du);
    const uint8_t now = (uint8_t)(sor3_r8(object + 0x6Cu) + more);
    sor3_w8(object + 0x6Cu, (int8_t)now > (int8_t)most ? most : now);
    sor3_w16(item + 0x0Cu, 0u);
    sor3_w8(item + 0x1Eu, 0u);
    sor3_w16(item, 0u);
    sor3_w8(item + 0x5Bu, 0u);
}

/* @routine $02319C
 * Stage 5 ($FFFB04, from 0), first scene, in step 4: every enemy loses one of its strength each frame. */
void sor3_poison_2319c(void) {
    enum { SCENE = 0xFFFB02, STAGE = 0xFFFB04, STEP = 0xFF881A };
    if (sor3_r16(STAGE) != 5u || sor3_r16(SCENE) != 0u || sor3_r8(STEP) != 4u) return;
    for (uint32_t foe = 0xFFE100u; foe < 0xFFE700u; foe += 0x100u) {
        if (sor3_r16(foe) == 0u) continue;
        const uint8_t left = (uint8_t)(sor3_r8(foe + 0x6Cu) - 1u);
        sor3_w8(foe + 0x6Cu, left);
        if (left != 0u) continue;
        const uint8_t bars = sor3_r8(foe + 0x8Au);
        if (bars != 0u) {
            sor3_w8(foe + 0x8Au, (uint8_t)(bars - 1u));
            sor3_w8(foe + 0x6Cu, 0x34u);
            sor3_w8(foe + 0x6Du, 0x34u);
            continue;
        }
        sor3_w8(foe + 0x58u, sor3_r8(foe + 0x58u) & 0x2Fu);
        frame(foe, 0x14u);
        sor3_w16(foe + 0x5Eu, 0u);
        sor3_w16(foe + 0x60u, 0u);
        sor3_w8(foe + 0x6Fu, 0u);
        sor3_w8(foe + 0x89u, 0u);
        sor3_w16(foe, 6u);
        sor3_w16(foe + 0x8Cu, 2u);
        sor3_w32(foe + 0x4Cu, 0xFFFAC400u);
        sor3_w16(foe + 0x36u, 0u);
    }
}

/* @routine $02323C
 * If the first enemy says so ($FFE1DE, bit 7), fight again; he says it until the other five
 * slots are free. */
void sor3_foe_freed_2323c(uint32_t object) {
    enum { SAYS = 0xFFE1DE };
    if ((sor3_r8(SAYS) & 0x80u) == 0u) return;
    sor3_w8(object + 0xDEu, sor3_r8(object + 0xDEu) & 0xFEu);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    frame(object, 0u);
    sor3_w16(object, 2u);
    if (used(0xFFE200u, 0x100u, 5u) == 0u) sor3_w8(SAYS, sor3_r8(SAYS) & 0x7Fu);
}

/* @routine $023328 */
void sor3_part_end_23328(uint32_t object) {
    enum { PARTS = 0xFFF55C };
    sor3_w8(PARTS, (uint8_t)(sor3_r8(PARTS) - 1u));
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
    sor3_w8(object + 0x58u, 0u);
    sor3_w16(object + 0x5Eu, 0u);
    sor3_w16(object + 0x60u, 0u);
}
