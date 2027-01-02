/* What bosses and lone enemies do to those they hold or look for, and dice. +$0E is an object's
 * frame (bit 0: looks right), +$1E flags of its picture (bit 0: its steps are through), +$3C its
 * height, +$40 and +$44 its place, +$48 to +$54 its speeds, +$58 flags of a hold, +$5E whom it
 * holds, +$60 who holds it. */
#include "sor3_b029.h"

#include "sor3_b003.h"
#include "sor3_b004.h"
#include "sor3_b007.h"
#include "sor3_b011.h"
#include "sor3_b013.h"

enum { PLAYER1 = 0xFFDF00, PLAYER2 = 0xFFE000, MARK_X = 0xFFF65E, MARK_Y = 0xFFF660, AT_RIM = 0xFFF515 };

static void frame(uint32_t object, uint16_t which) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | which);
}

static uint16_t distance(uint16_t a, uint16_t b) {
    const uint16_t d = (uint16_t)(a - b);
    return (d & 0x8000u) != 0u ? (uint16_t)(0u - d) : d;
}

static void add32(uint32_t at, uint32_t by) {
    sor3_w32(at, sor3_r32(at) + by);
}

static void flags_on(uint32_t at, uint8_t bits) {
    sor3_w8(at, sor3_r8(at) | bits);
}

/* `object` holds `other`. */
static void hold(uint32_t object, uint32_t other) {
    flags_on(object + 0x58u, 0x20u);
    flags_on(other + 0x58u, 0x10u);
    sor3_w16(object + 0x5Eu, (uint16_t)other);
    sor3_w16(object + 0x60u, 0u);
    sor3_w16(other + 0x60u, (uint16_t)object);
    sor3_w16(other + 0x5Eu, 0u);
}

/* One more frame of +$68; true when the last was before. */
static bool over(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0x68u) - 1u);
    sor3_w16(object + 0x68u, left);
    if ((left & 0x8000u) == 0u) return false;
    sor3_w16(object + 0x68u, 0u);
    flags_on(object + 0x1Eu, 0x10u);
    return true;
}

/* @routine $01FC4C
 * Called for, it dives at the one in the slot at $FFE100, takes hold of him, shakes him up and
 * down for a while and flies off with him. */
void sor3_foe_carries_off_1fc4c(uint32_t object) {
    enum { CALLED = 0xFFF514, PREY = 0xFFFFE100 };
    const uint16_t state = sor3_r16(object + 0xCEu);
    switch (sor3_index(0x01FC54u, state, 2u, 5u)) {
    case 0u: {
        const uint8_t called = sor3_r8(CALLED);
        sor3_w8(CALLED, called & 0xFEu);
        if ((called & 1u) == 0u) return;
        const bool right = (sor3_r16(PREY + 0x0Eu) & 1u) != 0u;
        flags_on(object + 0x1Eu, 0x10u);
        sor3_w16(object + 0xCEu, state + 2u);
        sor3_w32(object + 0x44u, sor3_r32(PREY + 0x44u) + (1u << 16));
        sor3_w32(object + 0x40u, sor3_r32(PREY + 0x40u) + (right ? 0xFEC00000u : 320u << 16));
        sor3_w32(object + 0x48u, right ? 6u << 16 : 0xFFFA0000u);
        sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) | right);
        sor3_w32(object + 0x3Cu, 0xFF300000u);
        sor3_w32(object + 0x4Cu, 6u << 16);
        sor3_w32(object + 0x90u, 0xFFFFE000u);
        return;
    }
    case 1u: {
        const uint16_t above = (uint16_t)(sor3_r16(object + 0x3Cu) - sor3_r16(PREY + 0x3Cu));
        if (distance(sor3_r16(PREY + 0x40u), sor3_r16(object + 0x40u)) <= 0x10u && above > 8u && above < 0x8000u) {
            sor3_w16(object + 0xCEu, state + 2u);
            hold(object, PREY);
            sor3_w32(object + 0x90u, 2u << 16);
            sor3_w16(object + 0xD0u, 12u);
            sor3_w8(object + 0x94u, 0u);
            sor3_w16(object + 0xD4u, 30u);
            frame(object, 0x1Au);
            return;
        }
        sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
        add32(object + 0x4Cu, sor3_r32(object + 0x90u));
        add32(object + 0x3Cu, sor3_r32(object + 0x4Cu));
        return;
    }
    case 2u:
        sor3_w16(object + 0xCEu, state + 2u);
        sor3_w16(object + 0xD0u, 15u);
        sor3_w32(object + 0x90u, 0xFFFFC000u);
        sor3_w16(object + 0xD4u, 156u);
        return;
    case 3u: {
        const uint16_t left = (uint16_t)(sor3_r16(object + 0xD4u) - 1u);
        sor3_w16(object + 0xD4u, left);
        if ((left & 0x8000u) != 0u) {
            sor3_w16(object + 0xCEu, state + 2u);
            sor3_sound_queue(0x35Bu);
            sor3_w32(object + 0x4Cu, 0xFFF40000u);
            sor3_w32(object + 0x48u, sor3_r32(object + 0x48u) << 2);
            return;
        }
        const uint8_t wait = (uint8_t)(sor3_r8(object + 0x94u) - 1u);
        sor3_w8(object + 0x94u, wait);
        if ((wait & 0x80u) == 0u) return;
        sor3_w8(object + 0x94u, 0u);
        const uint32_t by = sor3_r32(object + 0x90u);
        const uint16_t steps = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
        sor3_w16(object + 0xD0u, steps);
        if ((steps & 0x8000u) != 0u) {
            sor3_w16(object + 0xD0u, 30u);
            sor3_w32(object + 0x90u, 0u - by);
            sor3_w8(object + 0x94u, 6u);
        }
        sor3_foe_lift(object, sor3_r16_address(object + 0x5Eu), by);
        return;
    }
    default: {
        const uint32_t prey = sor3_r16_address(object + 0x5Eu), by = sor3_r32(object + 0x48u);
        sor3_w32(object + 0x50u, by);
        add32(prey + 0x40u, by);
        add32(prey + 0x02u, by);
        sor3_foe_lift(object, prey, sor3_r32(object + 0x4Cu));
        return;
    }
    }
}

/* @routine $020CEA
 * At the place of the one it belongs to, until that one's +$6D is set. */
void sor3_spark_at_20cea(uint32_t object) {
    const uint32_t other = sor3_r16_address(object + 0x60u);
    if (sor3_r8(other + 0x6Du) != 0u) {
        sor3_w8(object + 0x59u, 0u);
        sor3_w16(object, 0u);
        sor3_w8(object + 0x58u, 0u);
        sor3_w8(object + 0x1Eu, 0u);
        return;
    }
    sor3_w32(object + 0x40u, sor3_r32(other + 0x40u));
    sor3_w32(object + 0x44u, sor3_r32(other + 0x44u));
}

/* A frame of the double for each of the one it follows, 0xFF for none. */
SOR3_ADDR(k_frames, 0x020D70, 0x021ADC, 0x020D70);

/* @routine $020D04
 * A picture just before the one it belongs to; it moves on and shows every second frame. */
void sor3_double_20d04(uint32_t object) {
    const uint8_t turn = sor3_r8(object + 0x68u) ^ 1u;
    sor3_w8(object + 0x68u, turn);
    const uint32_t other = sor3_r16_address(object + 0x60u);
    sor3_w32(object + 0x40u, sor3_r32(other + 0x40u));
    sor3_w32(object + 0x44u, sor3_r32(other + 0x44u) + (1u << 16));
    sor3_w32(object + 0x3Cu, sor3_r32(other + 0x3Cu) - (1u << 16));
    const uint16_t theirs = sor3_r16(other + 0x0Eu);
    const uint8_t mine = *sor3_data(SOR3_ED(k_frames) + theirs / 2u, 1u);
    sor3_w16(object + 0x0Eu, theirs & 1u);
    if ((mine & 0x80u) != 0u) {
        sor3_w16(object + 0x10u, 0xFFFFu);
    } else {
        flags_on(object + 0x1Eu, 0x10u);
        sor3_w16(object + 0x0Eu, (theirs & 1u) | mine);
        if ((turn & 1u) != 0u) return;
        sor3_animate(object);
    }
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xEFu);
}

/* Five places round it in turn: up and to the side. */
SOR3_ADDR(k_bombs, 0x020F96, 0x021D02, 0x020F96);

/* @routine $020F0E
 * A burst each 5 frames in the last round, each 11 before. */
void sor3_bombs_drop_20f0e(uint32_t object) {
    const uint8_t left = (uint8_t)(sor3_r8(object + 0x99u) - 1u);
    sor3_w8(object + 0x99u, left);
    if ((left & 0x80u) == 0u) return;
    sor3_w8(object + 0x99u, (sor3_r8(object + 0x95u) & 0x80u) != 0u ? 4u : 10u);
    const uint8_t next = (uint8_t)(sor3_r8(object + 0x98u) + 1u), place = next < 5u ? next : 0u;
    sor3_w8(object + 0x98u, place);
    const uint32_t burst = sor3_slot_2105c();
    if (burst == 0u) return;
    const uint8_t *by = sor3_data(SOR3_ED(k_bombs) + 4u * place, 4u);
    const uint32_t up = (uint32_t)sor3_be16(by) << 16, side = (uint32_t)sor3_be16(by + 2u) << 16;
    sor3_w16(burst + 0x0Cu, sor3_r16(object + 0x0Cu));
    sor3_w8(burst + 0x1Eu, 0x1Cu);
    sor3_w32(burst + 0x44u, sor3_r32(object + 0x44u));
    sor3_w32(burst + 0x3Cu, sor3_r32(object + 0x3Cu) + up);
    sor3_w32(burst + 0x40u, sor3_r32(object + 0x40u) + side);
    sor3_sound_queue(0x35Au);
    sor3_burst_218e8(burst);
}

/* The places that it flies to, one after the other. */
SOR3_ADDR(k_rounds, 0x02102A, 0x021D96, 0x02102A);

/* @routine $020FAA
 * On to the next of four places; at the last one it comes down. */
unsigned sor3_foe_rounds_20faa(uint32_t object, const uint16_t rest[2]) {
    const uint8_t round = sor3_r8(object + 0x95u);
    const uint8_t *to = sor3_data(SOR3_ED(k_rounds) + 4u * round, 4u);
    const uint16_t x = sor3_be16(to), y = sor3_be16(to + 2u);
    uint16_t way;
    if (sor3_foe_near_2103a(object, x, y, &way)) {
        const uint8_t next = (uint8_t)(round + 1u);
        sor3_w8(object + 0x95u, next);
        if (next >= 4u) {
            sor3_w16(object, 6u);
            frame(object, 0x14u);
            sor3_w16(object + 0x8Cu, 2u);
            sor3_w32(object + 0x4Cu, 0xFFFAC400u);
            sor3_w8(object + 0x6Fu, 0x80u);
            sor3_w8(object + 0x95u, 0xFFu);
            sor3_w8(object + 0x99u, 0u);
            sor3_w8(object + 0x98u, 0u);
            return 1u;
        }
    }
    uint32_t bare[2];
    sor3_aim_22a04(object, way, (uint32_t)x << 16 | rest[0], (uint32_t)y << 16 | rest[1], bare);
    sor3_w32(object + 0x50u, 2u * sor3_r32(object + 0x48u));
    sor3_w32(object + 0x54u, 2u * sor3_r32(object + 0x4Cu));
    return 0u;
}

/* The last cry of each kind: a sample's number. */
SOR3_ADDR(k_cries, 0x021202, 0x021F6E, 0x021202);

/* @routine $0211B6
 * When its strength was used up (+$6F), it falls. */
bool sor3_foe_beaten_211b6(uint32_t object) {
    if ((sor3_r8(object + 0x6Fu) & 0x80u) == 0u) return false;
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0xCFu);
    flags_on(object + 0x5Au, 4u);
    sor3_w16(object, 0x10u);
    frame(object, 0x24u);
    sor3_sound_queue(0xF00200u | *sor3_data(SOR3_ED(k_cries) + sor3_r16(object + 0x0Cu) / 2u, 1u));
    return true;
}

/* `low` to `high` and the same of another: they overlap. Differences of 16 bits. */
static bool overlap(uint16_t low, uint16_t high, uint16_t other_low, uint16_t other_high) {
    return ((high - other_low) & 0x8000u) == 0u && ((low - other_high) & 0x8000u) != 0u;
}

/* @routine $021278
 * Its blow reaches both players that are near and in it: +$58 bit 2 says so, +$60 who. */
void sor3_reach_players_21278(uint32_t object) {
    for (uint32_t player = PLAYER1; player <= PLAYER2; player += 0x100u) {
        if (sor3_r16(player + 0x5Cu) != 0u || (sor3_r8(player + 0x58u) & 0x80u) == 0u) continue;
        if (sor3_near_118f6(object, player) < 0 || sor3_out_of_view_22fe0(object)) continue;
        const uint16_t left = sor3_r16(player + 0x20u), right = sor3_r16(player + 0x22u);
        if (left == 0u) continue;
        if (!overlap(sor3_r16(object + 0x28u), sor3_r16(object + 0x2Au), left, right)) continue;
        const uint16_t top = sor3_r16(player + 0x24u);
        if (!overlap(sor3_r16(object + 0x2Cu), sor3_r16(object + 0x2Eu), top, sor3_r16(player + 0x26u))) continue;
        flags_on(object + 0x58u, 4u);
        sor3_w16(player + 0x64u, (sor3_r8(object + 0x0Fu) & 1u) != 0u ? right : left);
        sor3_w16(player + 0x66u, top);
        flags_on(player + 0x58u, 8u);
        sor3_w16(player + 0x62u, 0x303u);
        sor3_w16(object + 0x60u, (uint16_t)player);
    }
}

/* @routine $021430
 * Take hold of a fighter who stands free on the floor, at most so far away to the side. */
void sor3_hold_take_21430(uint32_t object, uint32_t other, uint16_t apart) {
    const uint16_t state = sor3_r16(other);
    if (state == 0u || state >= 0x58u || sor3_r16(other + 0x5Cu) != 0u) return;
    if ((sor3_r8(other + 0x58u) & 0xB0u) != 0x80u || sor3_r16(other + 0x3Cu) != 0u) return;
    if (sor3_near_118f6(object, other) < 0 || sor3_out_of_view_22fe0(object)) return;
    if ((int16_t)distance(sor3_r16(other + 0x40u), sor3_r16(object + 0x40u)) > (int16_t)apart) return;
    const uint8_t right = sor3_r8(object + 0x0Fu) & 1u;
    sor3_w8(other + 0x58u, (uint8_t)((sor3_r8(other + 0x58u) & 0xFEu) | (right ^ 1u)));
    hold(object, other);
}

/* @routine $021622 */
void sor3_wall_first_21622(uint32_t object) {
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object + 0xD2u, 6u);
    sor3_hit_wall_2162c(object);
}

/* @routine $021796
 * @routine $021816
 * After a while it goes on, and ends with its picture's steps. */
void sor3_gone_on_21796(uint32_t object) {
    if (!over(object)) return;
    if ((sor3_r8(object + 0x1Eu) & 1u) != 0u) sor3_object_end_21572(object);
    add32(object + 0x40u, sor3_r32(object + 0x48u));
    add32(object + 0x44u, sor3_r32(object + 0x4Cu));
}

/* @routine $021848
 * After a while it rises in its first five steps, and ends with its picture's steps. */
void sor3_gone_up_21848(uint32_t object) {
    if (!over(object)) return;
    const uint8_t flags = sor3_r8(object + 0x1Eu);
    sor3_w8(object + 0x1Eu, flags & 0xFDu);
    if ((flags & 1u) != 0u) {
        sor3_object_end_21572(object);
    } else if (sor3_r16(object + 0x18u) < 5u) {
        add32(object + 0x3Cu, 0xFFFDE000u);
    }
}

/* @routine $021926 */
void sor3_wall_hit_21926(uint32_t object) {
    sor3_hit_wall_2162c(object);
    sor3_w16(object + 0x0Eu, 0x0Cu);
    sor3_w8(object + 0x7Cu, 0u);
    sor3_w8(object + 0x7Eu, 4u);
    sor3_w16(object, 0x12u);
    sor3_w16(object + 0x30u, 0x18u);
    flags_on(object + 0x58u, 0x80u);
    sor3_w16(0xFFF680u, 0u);
}

/* @routine $021C76
 * Which of 16 ways round leads to the place at $FFF65E. */
uint16_t sor3_way_to_mark_21c76(uint32_t object, sor3_seen_t *seen) {
    seen->x = sor3_r16(MARK_X);
    seen->y = sor3_r16(MARK_Y);
    sor3_look_place_21aba(object, seen);
    return sor3_way_round_21ca4(seen);
}

/* @routine $021D44 */
bool sor3_keep_apart_21d44(uint32_t object, uint16_t far, uint16_t *to) {
    sor3_w16(object + 0xD6u, sor3_r8(object + 0xF3u));
    sor3_seen_t seen = {0};
    if (!sor3_target_219f4(object, &seen)) return false;
    if (distance(seen.apart, far) <= 3u) sor3_w16(object + 0xD6u, 6u);
    const bool right = (seen.way & 1u) != 0u;
    *to = seen.apart == far ? 0xFFFFu : (seen.apart > far) == right ? 4u : 12u;
    return true;
}

/* @routine $021E06
 * The mark $30 above or below another, on the floor. Leaves the last border of the floor that it
 * was held against in `way`. */
void sor3_mark_beside_21e06(uint32_t object, uint32_t other, uint16_t *way) {
    const bool less = ((*way & 1u) != 0u) == (sor3_r16(object + 0xD4u) == 0u);
    const uint16_t y = (uint16_t)(sor3_r16(other + 0x44u) + (less ? 0xFFD0u : 0x30u));
    sor3_w16(MARK_X, sor3_r16(other + 0x40u));
    sor3_w16(MARK_Y, y);
    if (sor3_off_floor_2158c(y, way)) sor3_w16(MARK_Y, *way);
}

/* @routine $021EC6
 * Which of 16 ways round leads to a place beside another, first to the side. */
uint16_t sor3_way_beside_21ec6(uint32_t object, uint32_t other, uint16_t beside) {
    sor3_seen_t seen = {.x = (uint16_t)(sor3_r16(other + 0x40u) + beside), .y = sor3_r16(other + 0x44u)};
    sor3_w8(AT_RIM, 1u);
    sor3_look_place_21aba(object, &seen);
    return sor3_way_round_21ca4(&seen);
}

/* @routine $0229FC
 * $022A04 for the place of another. */
void sor3_aim_at_229fc(uint32_t object, uint16_t way, uint32_t other, uint32_t bare[2]) {
    sor3_aim_22a04(object, way, sor3_r32(other + 0x40u), sor3_r32(other + 0x44u), bare);
}

/* @routine $022A6E */
bool sor3_player1_gone_22a6e(void) {
    const uint16_t state = sor3_r16(PLAYER1);
    return state == 0u || state >= 0x58u;
}

/* @routine $022F82
 * Away when it is more than $80 out of the picture. */
unsigned sor3_left_behind_22f82(uint32_t object) {
    if (sor3_view_x_22f56(object) < 0x1F0u) return 0u;
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
    return 1u;
}

/* @routine $022F9A */
uint16_t sor3_random_below_22f9a(uint8_t n) {
    return n == 0u ? 0u : (uint16_t)((uint32_t)sor3_random_word_22fc8() * n >> 16);
}
