/* Batch 63: the objects of the street by their states (+$30): the weapons, the pick-ups, the
 * containers, and the smaller moving things of the stages. */
#include "sor1_game.h"

enum { STATE = 0x30 };

static void bits_set(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void bits_clear(uint32_t object, uint8_t bits) {
    sor1_w8(object + 1u, (uint8_t)(sor1_r8(object + 1u) & ~(uint32_t)bits));
}
static void add16(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }
static void add32(uint32_t at, uint32_t add) { sor1_w32(at, sor1_r32(at) + add); }
static void next_state(uint32_t object) { sor1_w8(object + STATE, sor1_r8(object + STATE) + 1u); }
/* Count a byte or a word down: true at 0. */
static bool count8(uint32_t at) {
    const uint8_t left = (uint8_t)(sor1_r8(at) - 1u);
    sor1_w8(at, left);
    return left == 0u;
}
static bool count16(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left == 0u;
}

/* After a weapon's state: the camera may leave it, and the touch (+$7C) is done. */
static void weapon_after(uint32_t object) {
    sor1_untaken_end(object);
    sor1_w8(object + 0x7Cu, 0u);
}

/* @routine $005C1E
 * A weapon that flies straight (animations at $06FA06). */
void sor1_weapon_5c1e(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_weapon_start_5c46(object); break;
    case 1u: sor1_weapon_lies(object); break;
    case 2u: sor1_fall_land(object); break;
    case 3u: sor1_weapon_flies(object); break;
    case 4u: sor1_weapon_throw(object); break;
    case 5u: sor1_count_end(object); break;
    case 6u: sor1_fall_rest(object); break;
    case 7u: sor1_weapon_end(object); break;
    default: break;
    }
    weapon_after(object);
}

/* @routine $006114
 * One that breaks in the hand (animations at $06FC1A). */
void sor1_weapon_6114(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_weapon_start_6132(object); break;
    case 1u: sor1_weapon_lies(object); break;
    case 2u: sor1_fall_land(object); break;
    case 3u: sor1_weapon_flies(object); break;
    case 4u: sor1_weapon_held_breaks(object); break;
    case 5u: sor1_count_end(object); break;
    default: break;
    }
    sor1_untaken_end(object);
}

/* @routine $0061BE
 * A piece of it. */
void sor1_weapon_piece(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_piece_start(object); break;
    case 1u: sor1_piece_fall(object); break;
    default: break;
    }
    weapon_after(object);
}

/* @routine $0061F6
 * One that is not thrown (animations at $06FA9A). */
void sor1_weapon_61f6(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_weapon_start_620a(object); break;
    case 1u: sor1_weapon_lies(object); break;
    case 2u: sor1_fall_land(object); break;
    case 3u: sor1_weapon_flies(object); break;
    case 4u: sor1_weapon_held(object); break;
    case 5u: sor1_count_end(object); break;
    default: break;
    }
    weapon_after(object);
}

/* @routine $006226
 * Another (animations at $06FB5A). */
void sor1_weapon_6226(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_weapon_start_623a(object); break;
    case 1u: sor1_weapon_lies(object); break;
    case 2u: sor1_fall_land(object); break;
    case 3u: sor1_weapon_flies(object); break;
    case 4u: sor1_weapon_held(object); break;
    case 5u: sor1_count_end(object); break;
    default: break;
    }
    weapon_after(object);
}

/* @routine $006256
 * One that is thrown in an arc and breaks (animations at $06FD42). */
void sor1_weapon_6256(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_weapon_start_6270(object); break;
    case 1u: sor1_weapon_lies(object); break;
    case 2u: sor1_fall_break(object); break;
    case 3u: sor1_weapon_lobbed(object); break;
    case 4u: sor1_weapon_lob(object); break;
    case 5u: sor1_count_end(object); break;
    case 6u: sor1_bursts_make(object); break;
    case 7u: sor1_count_end_6368(object); break;
    case 8u: sor1_frame_4_end(object); break;
    default: break;
    }
    weapon_after(object);
}

/* A pick-up: it falls, lies, and gives what it holds when it is taken. */
static void pickup(uint32_t object, void (*start)(uint32_t)) {
    switch (sor1_r8(object + STATE)) {
    case 0u: start(object); break;
    case 1u: sor1_state_fall_3(object); break;
    case 2u: sor1_state_none_69ca(object); break;
    default: break;
    }
    sor1_pickup_taken(object);
    sor1_passed_end(object);
}

/* @routine $006988
 * A player's whole strength. */
void sor1_pickup_strength(uint32_t object) { pickup(object, sor1_pickup_start_strength); }
/* @routine $006926
 * A quarter of it. */
void sor1_pickup_quarter(uint32_t object) { pickup(object, sor1_pickup_start_quarter); }
/* @routine $006948
 * A life. */
void sor1_pickup_life(uint32_t object) { pickup(object, sor1_pickup_start_life); }
/* @routine $006968
 * A special attack. */
void sor1_pickup_special(uint32_t object) { pickup(object, sor1_pickup_start_special); }
/* @routine $0068E2
 * Score, entry $0E. */
void sor1_pickup_score(uint32_t object) { pickup(object, sor1_pickup_start_score); }
/* @routine $006904
 * Score, entry $0A. */
void sor1_pickup_score_2(uint32_t object) { pickup(object, sor1_pickup_start_score_2); }

/* @routine $006AF4
 * A container that breaks to up to eight pieces, and those. */
void sor1_box_6af4(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_crate_start(object); break;
    case 1u: sor1_crate(object); break;
    case 2u: sor1_piece_falls(object); break;
    case 3u: sor1_state_4_after(object); break;
    case 4u: sor1_count_47_end(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $006C84
 * One that a hit throws up. */
void sor1_box_6c84(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_box_start_6c96(object); break;
    case 1u: sor1_box_6cac(object); break;
    case 2u: sor1_box_flies(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $0070C4
 * One that breaks to four pieces, and those. */
void sor1_box_70c4(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_box_start_70d6(object); break;
    case 1u: sor1_box_7142(object); break;
    case 2u: sor1_box_bounces(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $007370
 * One that a hit throws, and that bounces. */
void sor1_box_7370(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_box_start_7382(object); break;
    case 1u: sor1_box_7392(object); break;
    case 2u: sor1_box_bounces(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $007448
 * Another (animations at $06DB94). */
void sor1_box_7448(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_box_start_745a(object); break;
    case 1u: sor1_box_7392(object); break;
    case 2u: sor1_box_bounces(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $00746A
 * One that sends a piece too, and that piece. */
void sor1_box_746a(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_box_start_747c(object); break;
    case 1u: sor1_box_74a6(object); break;
    case 2u: sor1_box_bounces(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $007CBC
 * Another that bounces (animations at $06DEBE). */
void sor1_box_7cbc(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_box_start_7cce(object); break;
    case 1u: sor1_box_7cea(object); break;
    case 2u: sor1_box_bounces(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $00791A
 * One that breaks to eight pieces, and those. */
void sor1_box_791a(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_box_start_792e(object); break;
    case 1u: sor1_box_795a(object); break;
    case 2u: sor1_count_47_end_7a62(object); break;
    case 3u: sor1_piece_falls(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $007534
 * A type $45, which may come in by itself ($007546). */
void sor1_barrel(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_barrel_start(object); break;
    case 1u: sor1_box_moves(object); break;
    case 2u: sor1_box_bounces_75ee(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $00760C
 * A thing that only stands there (animations at $06EDC2). */
void sor1_object_760c(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_object_start_761c(object); break;
    case 1u: sor1_flag_1_7(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @routine $007214
 * A thing that goes by chance or by its state (animations at $06D5D2): it waits, and moves in depth. */
void sor1_object_7214(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: sor1_object_start_7238(object); break;
    case 1u: sor1_object_idle(object); break;
    case 2u: sor1_state_drift_on(object); break;
    case 3u: sor1_state_drift(object); break;
    case 4u: sor1_wait_state_6(object); break;
    case 5u: sor1_wait_state_3(object); break;
    case 6u: sor1_to_depth_30(object); break;
    case 7u: sor1_wait_state_8(object); break;
    case 8u: sor1_to_depth_58(object); break;
    default: break;
    }
    sor1_passed_end(object);
}

/* @inside $00688A
 * Count the frame's time (+$D) down; at 0 the object ends. */
static void frame_time_end(uint32_t object) {
    if (count8(object + 0x0Du)) sor1_object_end(object);
}

/* @inside $00686E */
static void short_lived_start(uint32_t object) {
    sor1_state_next(object, 0x06F0A2u, 0u, sor1_pickup_tile());
    if (sor1_r8(object + 0x50u) != 0u) sor1_w8(object + 0x0Au, 1u);
}

/* @routine $006862
 * A picture that shows for one frame's time: the first, or, with +$50 set, the second. */
void sor1_short_lived(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: short_lived_start(object); break;
    case 1u: frame_time_end(object); break;
    default: break;
    }
}

/* @inside $0068AE */
static void falls_with(uint32_t object) {
    const uint32_t of = sor1_r16(object + 0x3Eu);
    uint16_t height;
    if ((sor1_r8(of + 1u) & 0x40u) == 0u) {
        sor1_place_copy(of, object);
        if (sor1_ground_here(object, &height) == 0u) {
            sor1_w16(object + 0x18u, height);
            return;
        }
    }
    sor1_w8(of + 1u, sor1_r8(of + 1u) & 0xDFu);
    sor1_object_end(object);
}

/* @inside $0068A0 */
static void falls_with_start(uint32_t object) {
    sor1_state_next(object, 0x06F0CCu, 0u, sor1_pickup_tile());
    falls_with(object);
}

/* @routine $006894
 * What lies on the ground under the object at +$3E while that one is in the air, till bit 6 of
 * its +1 is set. Then it ends, and bit 5 of the other's +1 is cleared. */
void sor1_shadow(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: falls_with_start(object); break;
    case 1u: falls_with(object); break;
    default: break;
    }
}

/* @inside $0067B6 */
static void sign_start(uint32_t object) {
    const bool stage_8 = sor1_r16(0xFFFF02u) == 7u;
    const uint16_t tile = sor1_pickup_tile_4(object);
    bits_set(object, 2u);
    sor1_w16(object + 0x52u, sor1_r16(0xFFE002u));
    sor1_w16(object + 0x10u, stage_8 ? 0x28u : 0xF0u);
    sor1_w16(object + 0x14u, 0x71u);
    sor1_w16(object + 0x18u, 0u);
    sor1_state_next(object, 0x06F06Eu, stage_8 ? 2u : 0u, tile);
}

/* @inside $0067F2 */
static void sign_blink_start(uint32_t object) {
    sor1_w8(object + 0x50u, 4u);
    sor1_state_next_cf(object);
}

/* @inside $006810 */
static void sign_off(uint32_t object) {
    if (!count8(object + 0x0Du)) return;
    next_state(object);
    bits_set(object, 1u);
    sor1_w8(object + 0x0Du, 6u);
}

/* @inside $006828 */
static void sign_on(uint32_t object) {
    if (!count8(object + 0x0Du)) return;
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x50u) - 1u);
    sor1_w8(object + 0x50u, left);
    if ((left & 0x80u) == 0u) {
        sor1_state_next_cf(object);
        sor1_w8(object + STATE, sor1_r8(object + STATE) - 2u);
        return;
    }
    if (sor1_r16(object + 0x52u) != sor1_r16(0xFFE002u)) {
        sor1_object_end(object);
        return;
    }
    next_state(object);
    sor1_w8(object + 0x0Du, 0x30u);
}

/* @inside $006856 */
static void sign_again(uint32_t object) {
    if (count8(object + 0x0Du)) sor1_w8(object + STATE, sor1_r8(object + STATE) - 3u);
}

/* @routine $0067A4
 * The sign to go on, at the screen's right, or its left in stage 8: it blinks five times with sound
 * $CF, waits $30 frames and begins again, until the camera has moved. */
void sor1_go_sign(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: sign_start(object); break;
    case 1u: sign_blink_start(object); break;
    case 2u: sign_off(object); break;
    case 3u: sign_on(object); break;
    case 4u: sign_again(object); break;
    default: break;
    }
}

/* @inside $006D56 */
static void hanging_start(uint32_t object) {
    sor1_w16(object + 0x18u, 0x50u);
    sor1_w16(object + 0x60u, 0x50u);
    sor1_w8(object + 0x47u, 0x14u);
    sor1_state_next_shown(object, 0x06D2A6u);
}

/* @inside $006D72 */
static void hanging_wait(uint32_t object) {
    if (!count8(object + 0x47u)) return;
    sor1_w8(object + 0x47u, 4u);
    sor1_w8(object + 0x0Au, sor1_r8(object + 0x0Au) + 1u);
    next_state(object);
}

/* @inside $006D88 */
static void hanging_drop(uint32_t object) {
    sor1_w16(object + 0x24u, 3u);
    next_state(object);
}

/* @inside $006D94 */
static void hanging_fall(uint32_t object) {
    uint16_t height;
    add32(object + 0x24u, 0x5800u);
    sor1_move(object);
    if (sor1_ground_under(object, 0x18u, &height) == 0u) return;
    sor1_w8(object + 0x47u, 1u);
    hanging_wait(object);
}

/* @inside $006DB2 */
static void hanging_again(uint32_t object) {
    const uint16_t x = sor1_r16(object + 0x10u), y = sor1_r16(object + 0x60u);
    sor1_container_end(object);
    sor1_w16(object + 0x10u, x);
    sor1_w16(object + 0x18u, y);
    sor1_w8(object, 0x14u);
    sor1_w32(object + 4u, 0x0006D2A6u);
    bits_set(object, 0x40u);
}

/* @routine $006D40
 * A type $14, a drop: it forms at height $50, falls to the ground, bursts there, and starts
 * again. */
void sor1_drop(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: hanging_start(object); break;
    case 1u: hanging_wait(object); break;
    case 2u: hanging_wait(object); break;
    case 3u: hanging_drop(object); break;
    case 4u: hanging_fall(object); break;
    case 5u: hanging_wait(object); break;
    case 6u: hanging_again(object); break;
    default: break;
    }
}

/* @inside $006DEE */
static void lamp_start(uint32_t object) {
    sor1_w16(object + 0x18u, sor1_be16(sor1_data(0x006E06u + sor1_r8(object + 0x49u) * 2u, 2u)));
    sor1_state_next_shown(object, 0x06D2E6u);
}

/* @inside $006E0E */
static void lamp_step(uint32_t object) {
    if (sor1_r8(object + 0x40u) == 0u) return;
    if (sor1_r8(0xFFFA54u) == 0u) bits_clear(object, 4u);
    else bits_set(object, 4u);
}

/* @routine $006DDC
 * A thing at the height that +$49 chooses in the table at $006E06; with +$40 set, bit 2 of its +1
 * goes with $FFFA54. */
void sor1_object_6ddc(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: lamp_start(object); break;
    case 1u: lamp_step(object); break;
    default: break;
    }
}

/* @inside $006E46 */
static void paper_start(uint32_t object) {
    bits_set(object, 0x40u);
    sor1_state_next(object, 0x06D32Eu, sor1_r8(object + 0x60u) != 0u ? 2u : 0u, 0u);
}

/* @inside $006E60 */
static void paper_go(uint32_t object) {
    sor1_w16(object + 0x24u, 4u);
    sor1_w16(object + 0x1Cu, 0xFFF6u);
    sor1_w16(object + 0x20u, 2u);
    bits_set(object, 4u);
    next_state(object);
}

/* @inside $006E7E */
static void paper_fly(uint32_t object) {
    if (sor1_r16(object + 0x28u) < 0x60u) {
        sor1_container_end(object);
        return;
    }
    add32(object + 0x24u, 0xFFFFE800u);
    sor1_move(object);
}

/* @inside $006E94 */
static void paper_rest(uint32_t object) {
    if (!sor1_near_screen(object)) sor1_container_end(object);
}

/* @routine $006E2A
 * A type $12, blown to the left 10 pixels a frame until it is off the screen; a special
 * attack ($FFFA1A) stops it for good. */
void sor1_blown(uint32_t object) {
    if (sor1_r16(0xFFFA1Au) != 0u) sor1_w8(object + STATE, 3u);
    switch (sor1_r8(object + STATE)) {
    case 0u: paper_start(object); break;
    case 1u: paper_go(object); break;
    case 2u: paper_fly(object); break;
    case 3u: paper_rest(object); break;
    default: break;
    }
}

/* @inside $006EB2 */
static void blower_start(uint32_t object) {
    bits_set(object, 0x4Bu);
    sor1_state_next_0(object, 0x06D32Eu, 0u);
}

/* Up to four pieces, by the records at $006F1E: X from the screen's right, depth, height, and
 * what goes in +$60. */
static void blower_send(uint32_t object, uint16_t right) {
    next_state(object);
    sor1_w16(object + 0x62u, 8u);
    uint32_t made;
    for (uint32_t i = 0; i < 4u && sor1_free_cd00(&made); i++) {
        const uint8_t *from = sor1_data(0x006F1Eu + i * 8u, 8u);
        sor1_w8(made, 0x12u);
        sor1_w16(made + 0x10u, (uint16_t)(sor1_be16(from) + right));
        sor1_w16(made + 0x14u, sor1_be16(from + 2));
        sor1_w16(made + 0x18u, sor1_be16(from + 4));
        sor1_w8(made + 0x60u, from[7]);
    }
}

static uint16_t screen_right(void) { return (uint16_t)(sor1_r16(0xFFE01Eu) + 0x140u); }

/* @inside $006EC2 */
static void blower_wait(uint32_t object) {
    const uint16_t place = sor1_be16(sor1_data(0x006F3Eu + sor1_r16(object + 0x60u) * 2u, 2u));
    if ((place & 0x8000u) != 0u) {
        sor1_container_end(object);
        return;
    }
    const uint16_t right = screen_right();
    if (right < place) return;
    add16(object + 0x60u, 1u);
    sor1_w8(0xFFFA54u, 1u);
    blower_send(object, right);
}

/* @inside $006F4A */
static void blower_more(uint32_t object) {
    if (count16(object + 0x62u)) blower_send(object, screen_right());
}

/* @inside $006F5E */
static void blower_pause(uint32_t object) {
    next_state(object);
    sor1_w16(object + 0x62u, 0x40u);
}

/* @inside $006F6A */
static void blower_again(uint32_t object) {
    if (!count16(object + 0x62u)) return;
    sor1_w8(object + STATE, 1u);
    sor1_w8(0xFFFA54u, 0u);
}

/* @routine $006E9E
 * What sends those: at each place of the table at $006F3E that the screen's right reaches, three
 * times four pieces, with $FFFA54 set. */
void sor1_blower(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: blower_start(object); break;
    case 1u: blower_wait(object); break;
    case 2u: blower_more(object); break;
    case 3u: blower_more(object); break;
    case 4u: blower_pause(object); break;
    case 5u: blower_again(object); break;
    default: break;
    }
}

/* @inside $006F94 */
static void rain_start(uint32_t object) {
    bits_set(object, 1u);
    if (sor1_r8(object + 0x0Bu) == 0u && screen_right() < sor1_r16(object + 0x10u)) return;
    bits_clear(object, 1u);
    bits_set(object, 0x4Eu);
    if (sor1_r8(object + 0x0Bu) != 0u) {
        sor1_w16(object + 0x1Cu, 0xFFFCu);
        sor1_w16(object + 0x24u, 8u);
        sor1_w8(object + STATE, 3u);
        sor1_animation_set(object, 0x06D5EEu, 0u, 0u);
        return;
    }
    sor1_w16(0xFFFA5Eu, 0u); /* and $FFFA5F */
    sor1_w8(object + 0x52u, 5u);
    sor1_state_next_0(object, 0x06D5EEu, 0u);
}

/* @inside $00706E: the fourth of them for good, and the end. */
static void rain_stop(uint32_t object) {
    (void)sor1_palette_load(0x0070C0u);
    sor1_container_end(object);
}

/* @inside $006FEE */
static void rain_send(uint32_t object) {
    sor1_five_colours();
    for (uint32_t i = 0; i < 7u; i++) {
        const uint8_t *from = sor1_data(0x00702Cu + i * 6u, 6u);
        uint32_t made;
        if (!sor1_free_cd00(&made) && !sor1_free_d080(&made)) break;
        sor1_w8(made, 0x17u);
        sor1_w8(made + 0x0Bu, 1u);
        sor1_w16(made + 0x10u, sor1_be16(from));
        sor1_w16(made + 0x14u, sor1_be16(from + 2));
        sor1_w16(made + 0x18u, sor1_be16(from + 4));
    }
    sor1_w16(object + 0x50u, 8u);
    next_state(object);
}

/* @inside $007056 */
static void rain_wait(uint32_t object) {
    sor1_five_colours();
    if (!count16(object + 0x50u)) return;
    if (count8(object + 0x52u)) {
        rain_stop(object);
        return;
    }
    sor1_w8(object + STATE, 1u);
}

/* @inside $00707C */
static void rain_fall(uint32_t object) {
    if (sor1_r16(object + 0x18u) < 0xA0u) {
        sor1_move(object);
        return;
    }
    sor1_container_end(object);
}

/* @routine $006F7C
 * A type $17: once on the screen, it sends up to seven that fall (those have +$B set), five
 * times, while a colour of the palette changes. A special attack ($FFFA1A) ends it. */
void sor1_faller(uint32_t object) {
    if (sor1_r16(0xFFFA1Au) != 0u) {
        rain_stop(object);
        return;
    }
    switch (sor1_r8(object + STATE)) {
    case 0u: rain_start(object); break;
    case 1u: rain_send(object); break;
    case 2u: rain_wait(object); break;
    case 3u: rain_fall(object); break;
    default: break;
    }
}

/* @inside $0071EE */
static void lit_start(uint32_t object) {
    sor1_w16(object + 0x18u, 0x60u);
    sor1_state_next_shown(object, 0x06D672u);
}

/* @inside $0071FE */
static void lit_step(uint32_t object) {
    if ((sor1_r8(0xFFFA05u) & 0x40u) != 0u && sor1_r16(0xFFF50Eu) != 0u) sor1_w8(object + 0x0Au, 1u);
}

/* @routine $0071DC
 * A thing at height $60 that shows its second frame after bit 6 of $FFFA05 is set while the
 * number of the bosses' bars, $FFF50E, is not 0. */
void sor1_object_71dc(uint32_t object) {
    bits_set(object, 0x80u);
    switch (sor1_r8(object + STATE)) {
    case 0u: lit_start(object); break;
    case 1u: lit_step(object); break;
    default: break;
    }
}

/* @inside $007C94 */
static void press_part_step(uint32_t object) {
    const uint32_t of = sor1_r16(object + 0x50u);
    const uint8_t state = sor1_r8(of + STATE);
    if (state >= 7u || (state == 6u && (uint16_t)(sor1_r16(object + 0x18u) + 0x18u) >= sor1_r16(of + 0x18u))) {
        sor1_container_end(object);
    }
}

/* @inside $007C7C */
static void press_part_start(uint32_t object) {
    add16(object + 0x18u, (uint16_t)-0x1B);
    bits_set(object, 0x40u);
    sor1_state_next_2(object, 0x06E4A0u, 0u);
    press_part_step(object);
}

/* @routine $007C70
 * A type $43, a part of the object at +$50 ($007A6C): it ends when that one comes back up to it
 * (state 6) or is past that. */
void sor1_press_part(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: press_part_start(object); break;
    case 1u: press_part_step(object); break;
    default: break;
    }
}

static void place(uint32_t object, uint16_t x, uint16_t z, uint16_t y) {
    sor1_w16(object + 0x10u, x);
    sor1_w16(object + 0x14u, z);
    sor1_w16(object + 0x18u, y);
}

/* @inside $007D56 */
static void still_7d56(uint32_t object) {
    bits_set(object, 0x18u);
    place(object, 0x3B0u, 0xF0u, 0u);
    sor1_state_next_shown(object, 0x06E7EAu);
}

/* @routine $007D4A
 * A thing that only stands at X $3B0. */
void sor1_object_7d4a(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: still_7d56(object); break;
    default: break;
    }
}

/* @inside $007D88 */
static void lift_start(uint32_t object) {
    bits_set(object, 8u);
    place(object, 0x300u, 0u, 0xA0u);
    sor1_state_next_shown(object, 0x06E822u);
}

/* @inside $007DAA */
static void lift_wait(uint32_t object) {
    if (sor1_r8(0xFFFA15u) == 0u) return;
    next_state(object);
    sor1_w32(object + 0x24u, 0x00085E00u);
    sor1_sound_queue(0xC8u);
}

/* @inside $007DC4 */
static void lift_go(uint32_t object) {
    if (sor1_r8(0xFFFA15u) == 0u) {
        sor1_w8(object + STATE, 1u);
        sor1_w16(object + 0x18u, 0xA0u);
        sor1_sound_queue(0xC9u);
        return;
    }
    sor1_move(object);
    if (sor1_r16(object + 0x18u) >= 0x160u) sor1_w16(object + 0x18u, 0u);
}

/* @routine $007D7A
 * What goes by, downward and again from the top, while $FFFA15 is set, with sounds $C8 and
 * $C9 at the start and the stop. */
void sor1_object_7d7a(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: lift_start(object); break;
    case 1u: lift_wait(object); break;
    case 2u: lift_go(object); break;
    default: break;
    }
}

/* @inside $007DFC */
static void still_7dfc(uint32_t object) {
    bits_set(object, 8u);
    place(object, 0x300u, 1u, 0xA0u);
    sor1_state_next_shown(object, 0x06E84Cu);
}

/* @routine $007DF0
 * A thing that only stands at X $300. */
void sor1_object_7df0(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: still_7dfc(object); break;
    default: break;
    }
}

/* @inside $007E2C */
static void eight_start(uint32_t object) {
    sor1_w8(object + 0x60u, 8u);
    bits_set(object, 1u);
    sor1_state_next_shown(object, 0x06E84Cu);
}

/* @inside $007E42 */
static void eight_wait(uint32_t object) {
    if (!count8(object + 0x60u)) return;
    sor1_w8(0xFFFA0Du, 1u);
    sor1_container_end(object);
}

/* @routine $007E20
 * Sets $FFFA0D after eight frames, unseen. */
void sor1_object_7e20(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: eight_start(object); break;
    case 1u: eight_wait(object); break;
    default: break;
    }
}

/* @inside $007650 */
static void glass_start(uint32_t object) {
    sor1_state_next_shown(object, 0x06ED4Au);
    sor1_w8(object + 0x0Au, sor1_r8(object + 0x0Bu));
}

/* @routine $007644
 * A type $44, a piece that falls, of the frame that +$B chooses. */
void sor1_object_7644(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: glass_start(object); break;
    case 1u: sor1_piece_falls(object); break;
    default: break;
    }
}

/* @inside $006748 */
static void still_6748(uint32_t object) {
    place(object, 0x78u, 0x70u, 0x30u);
    bits_set(object, 0x5Eu);
    sor1_state_next_0(object, 0x00676Eu, 0u);
}

/* @routine $00673C
 * A thing that only stands on the screen at X $78 (animation at $00676E). */
void sor1_object_673c(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: still_6748(object); break;
    default: break;
    }
}
