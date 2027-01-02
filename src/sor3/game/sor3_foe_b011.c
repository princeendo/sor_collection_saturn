/* Pieces of enemies' states, most of them of the kinds $3A and $3C (two that fight together).
 * +$00 is the state, +$0C the kind, +$0E the frame (bit 0: looks right), +$40 and +$44 the
 * place, +$3C the height, +$48 to +$54 speeds, +$CC the partner, +$D8 the player in view,
 * +$DF the level. */
#include "sor3_b011.h"

enum { CAMERA_X = 0xFFF710, COLOURS = 0xFFFAA0, FADE_LEFT = 0xFFF800, FADE_STEP = 0xFFF802 };

static void set_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }
static void clear_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) & (uint8_t)~bits); }

static void frame(uint32_t object, uint16_t now) {
    sor3_w16(object + 0x0Eu, (uint16_t)((sor3_r16(object + 0x0Eu) & 1u) | now));
}

static void state(uint32_t object, uint16_t next, uint16_t now) {
    sor3_w16(object, next);
    frame(object, now);
}

/* One frame less at +$D0 or +$D4. True: the time is over. */
static bool run_out(uint32_t at) {
    const uint16_t left = (uint16_t)(sor3_r16(at) - 1u);
    sor3_w16(at, left);
    return (left & 0x8000u) != 0u;
}

/* The object's $20 bytes from +$E0 on, by its level. */
static void level_values(uint32_t object, uint32_t table, uint32_t last) {
    const uint32_t level = sor3_r8(object + 0xDFu);
    const uint8_t *const from = sor3_data(table + 0x20u * (level > last ? last : level), 0x20u);
    for (uint32_t i = 0u; i < 0x20u; i++) sor3_w8(object + 0xE0u + i, from[i]);
}

SOR3_ADDR(k_pair_levels, 0x01A89A, 0x01B6D0, 0x01A89A);
SOR3_ADDR(k_pair_colours, 0x01A95A, 0x01B790, 0x01A95A);

/* @routine $01A7A0
 * The first state of the two partners. */
void sor3_foe_1a7a0(uint32_t object) {
    set_bits(object + 0xDEu, 0x14u);
    set_bits(object + 0x1Eu, 4u);
    clear_bits(object + 0x58u, 0x80u);
    uint32_t partner = 0xFFE200u; /* the original looks for it, and then takes this one */
    if (sor3_r8(object + 0x0Du) != 0x3Cu) {
        set_bits(object + 0xC5u, 1u);
        set_bits(object + 0x1Eu, 0x80u);
        frame(object, 6u);
    } else {
        frame(object, 0u);
        set_bits(object + 0xC5u, 2u);
        clear_bits(object + 0x1Eu, 0x80u);
        partner = 0xFFE100u;
        while (partner < 0xFFE600u && sor3_r16(partner + 0x0Cu) != 0x3Au) partner += 0x100u;
    }
    sor3_w16(object + 0xCCu, (uint16_t)partner);
    level_values(object, SOR3_ED(k_pair_levels), 5u);
    sor3_w16(object + 0x30u, 4u);
    set_bits(object + 0xC5u, 0x80u);
    sor3_w16(object + 0xCAu, sor3_r16(object + 0xFAu));
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object, 0x22u);
    const uint8_t *const colours = sor3_data(SOR3_ED(k_pair_colours), 0x20u);
    for (uint32_t i = 0u; i < 0x20u; i += 2u) sor3_w16(COLOURS + i, sor3_be16(colours + i));
    sor3_w16(FADE_LEFT, 0u);
    sor3_w16(FADE_STEP, 0u);
    sor3_w16(0xFFF804, 0u);
    sor3_w16(0xFFF806, 0u);
    sor3_w32(0xFFF720, 0x4FC00082u);
}

/* @routine $01AA0C
 * Each `wait` frames one step more of a fade in: sixteen colours times the step / 8. */
void sor3_fade_step(uint32_t from, uint32_t to, uint16_t wait) {
    if (!run_out(FADE_LEFT)) return;
    sor3_w16(FADE_LEFT, wait);
    const uint16_t step = (uint16_t)(sor3_r16(FADE_STEP) + 1u);
    sor3_w16(FADE_STEP, step);
    for (uint32_t i = 0u; i < 0x20u; i += 2u) {
        const uint16_t colour = sor3_r16(from + i);
        uint32_t faded = 0u;
        for (uint32_t shift = 0u; shift < 12u; shift += 4u) {
            const uint32_t part = (colour >> shift & 0x0Fu) * step & 0xFFFFu;
            faded |= (part >> 3 & 0xFFFEu) << shift;
        }
        sor3_w16(to + i, (uint16_t)faded);
    }
    sor3_w8(0xFFF500, 1u);
}

/* @routine $01B398 */
void sor3_foe_1b398(uint32_t object) {
    sor3_w16(object + 0x3Cu, 0u);
    state(object, 2u, 0u);
    set_bits(object + 0x58u, 0x80u);
}

/* @routine $01B9D8 */
void sor3_foe_1b9d8(uint32_t object) {
    set_bits(object + 0xDEu, 1u);
    clear_bits(object + 0x1Eu, 0x10u);
    clear_bits(object + 0x58u, 0x80u);
    if ((sor3_r8(object + 0xC5u) & 0x20u) != 0u) return;
    set_bits(object + 0x1Eu, 0x10u);
    sor3_w16(object + 0xCEu, 9u);
    set_bits(object + 0x58u, 0x80u);
    state(object, 2u, 0u);
}

/* Neither of the two holds the other any more. Returns the partner. */
static uint32_t pair_part(uint32_t object) {
    const uint32_t partner = sor3_r16_address(object + 0xCCu);
    clear_bits(object + 0xC5u, 0x7Cu);
    clear_bits(partner + 0xC5u, 0x7Cu);
    clear_bits(object + 0xBAu, 0x1Fu);
    clear_bits(partner + 0xBAu, 0x1Fu);
    return partner;
}

/* @routine $01BF8C
 * Part the two and end what the partner does. Returns the partner. */
uint32_t sor3_pair_end(uint32_t object) {
    const uint32_t partner = pair_part(object);
    sor3_w16(partner + 0xCEu, 0u);
    sor3_w16(partner + 0xD0u, 0u);
    return partner;
}

/* @routine $01BFB2
 * The same, but what the partner does ends only from its step $0F on. */
void sor3_pair_part(uint32_t object) {
    const uint32_t partner = pair_part(object);
    if (sor3_r16(partner + 0xCEu) < 0x0Fu) return;
    sor3_w16(partner + 0xCEu, 0u);
    sor3_w16(partner + 0xD0u, 0u);
}

/* @routine $01C024
 * Whether the player in view is between the two. */
bool sor3_pair_around(uint32_t object) {
    const uint16_t x = sor3_r16(sor3_r32(object + 0xD8u) + 0x40u);
    const uint16_t here = (uint16_t)(x - sor3_r16(object + 0x40u));
    const uint16_t there = (uint16_t)(x - sor3_r16(sor3_r16_address(object + 0xCCu) + 0x40u));
    return ((here ^ there) & 0x8000u) != 0u;
}

SOR3_ADDR(k_levels_1c0f2, 0x01C17C, 0x01CF80, 0x01C17C);

/* @routine $01C0F2
 * The first state of another kind. */
void sor3_foe_1c0f2(uint32_t object) {
    for (uint32_t i = 0xC4u; i <= 0xCCu; i += 2u) sor3_w16(object + i, 0u);
    level_values(object, SOR3_ED(k_levels_1c0f2), 5u);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0x30u, 4u);
    sor3_w8(object + 0x1Eu, (sor3_r8(object + 0x1Eu) & 0xEFu) | 0x84u);
    clear_bits(object + 0x58u, 0x80u);
    sor3_w8(object + 0x5Au, (sor3_r8(object + 0x5Au) & 0xF7u) | 0x90u);
    set_bits(object + 0xDEu, 0x10u);
    sor3_w16(object + 0x0Au, sor3_r16(object + 0x0Au) & 0x7FFFu);
    sor3_w32(0xFFF720, 0x4FC00082u);
    sor3_w16(object, 0x24u);
    sor3_w16(object + 0x0Eu, 1u);
    sor3_w8(0xFFF509, sor3_r8(object + 0xFAu));
}

/* @routine $01CB6E
 * The last steps (+$CE) of an enemy; then the stage ends. */
void sor3_foe_1cb6e(uint32_t object) {
    switch (sor3_index(0x01CB76u, sor3_r16(object + 0xCEu), 2u, 3u)) {
    case 0u:
        if (!run_out(object + 0xD4u)) return;
        frame(object, 0x34u);
        sor3_w16(object + 0xCEu, 2u);
        return;
    case 1u:
        if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
        frame(object, 0x36u);
        sor3_w16(object + 0xCEu, 4u);
        sor3_w16(object + 0xD0u, 0xA5u);
        return;
    default:
        if (run_out(object + 0xD0u)) sor3_w8(0xFFF60D, 1u);
        return;
    }
}

/* @routine $01CBD2 */
void sor3_foe_1cbd2(uint32_t object) { state(object, 0x16u, 4u); }

/* @routine $01CC6E
 * Off the screen choose the corner that the player in view is not in. */
void sor3_foe_1cc6e(uint32_t object) {
    const uint16_t camera = sor3_r16(CAMERA_X);
    const int16_t x = (int16_t)sor3_r16(object + 0x40u);
    if ((int16_t)(uint16_t)(camera - 8u) <= x && (int16_t)(uint16_t)(camera + 0x138u) >= x) return;
    if ((sor3_r8(0xFFF609) & 1u) != 0u) {
        sor3_w16(object + 0xCEu, 0x0Bu);
        return;
    }
    const uint32_t player = sor3_r32(object + 0xD8u);
    const bool far = sor3_r16(player + 0x44u) <= 0xC2u;
    const bool right = (uint16_t)(camera + 0xA0u) < sor3_r16(player + 0x40u);
    sor3_w16(object + 0xD4u, far != right ? 1u : 0u);
    sor3_w16(object + 0xD6u, 0x1Cu);
    sor3_w16(object + 0xD0u, 0x14u);
    sor3_w16(object + 0xCEu, 7u);
}

/* @routine $01D558
 * Wait, then begin anew. */
void sor3_foe_1d558(uint32_t object) {
    if (!run_out(object + 0xD0u)) return;
    clear_bits(object + 0xDEu, 1u);
    sor3_w8(0xFFF508, 0u);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object + 0x3Cu, 0u);
    set_bits(object + 0x58u, 0x80u);
    state(object, 2u, (sor3_r8(object + 0xB2u) & 1u) != 0u ? 0u : 0x5Cu);
}

/* @routine $01D9F0
 * Nothing. */
void sor3_foe_1d9f0(uint32_t object) { (void)object; }

/* @routine $01DF1A
 * One eighth of a turn from the heading so far (+$70) to the wanted one, the shorter way. */
uint16_t sor3_fly_turn(uint32_t object, uint16_t wanted) {
    const uint16_t now = sor3_r16(object + 0x70u);
    if (wanted == now) return wanted;
    const uint16_t behind = (uint16_t)(((now + 4u) & 7u) - wanted);
    bool up = behind <= 3u;
    if (!up) {
        const uint16_t over = (uint16_t)(now - wanted);
        up = (over & 0x8000u) != 0u && (uint16_t)(0u - over) < 4u;
    }
    return (uint16_t)(up ? now + 1u : now - 1u) & 7u;
}

/* For each heading two signs: into the screen and along it. */
SOR3_ADDR(k_headings, 0x01DFA6, 0x01EDA4, 0x01DFA6);

static int32_t along(int8_t sign, int32_t step) { return sign == 0 ? 0 : sign > 0 ? step : -step; }

/* @routine $01DF52
 * Add to the speeds the step +$72 in the heading: all of it along the screen (+$50), half of
 * it into the screen (+$54). */
void sor3_fly_speed(uint32_t object) {
    const uint32_t heading = sor3_r16(object + 0x70u) & 7u;
    const int32_t step = (int32_t)((uint32_t)sor3_r16(object + 0x72u) << 16) >> 4;
    const uint8_t *const signs = sor3_data(SOR3_ED(k_headings) + 2u * heading, 2u);
    const int32_t into = along((int8_t)signs[0], step) >> 1;
    sor3_w32(object + 0x54u, sor3_r32(object + 0x54u) + (uint32_t)into);
    sor3_w32(object + 0x50u, sor3_r32(object + 0x50u) + (uint32_t)along((int8_t)signs[1], step));
}

SOR3_ADDR(k_heading_frames, 0x01DFC4, 0x01EDC2, 0x01DFC4);

/* @routine $01DFB6
 * The frame of a heading. */
void sor3_fly_frame(uint32_t object) {
    const uint16_t heading = (uint16_t)(2u * sor3_r16(object + 0x70u));
    const uint32_t at = SOR3_ED(k_heading_frames) + (uint32_t)(int32_t)(int16_t)heading;
    sor3_w16(object + 0x0Eu, sor3_be16(sor3_data(at, 2u)));
}

SOR3_ADDR(k_levels_1e3ce, 0x01E3F2, 0x01F1F0, 0x01E3F2);

/* @routine $01E3CE */
void sor3_foe_1e3ce(uint32_t object) { level_values(object, SOR3_ED(k_levels_1e3ce), 9u); }

/* @routine $01EADC
 * Hover between the heights +$FC and +$FE: the speed +$90 gets slower that way or turns. */
void sor3_foe_hover(uint32_t object) {
    const int16_t height = (int16_t)sor3_r16(object + 0x3Cu);
    uint32_t speed = sor3_r32(object + 0x90u);
    if (height > (int16_t)(uint16_t)(0u - sor3_r16(object + 0xFCu))) {
        speed -= 0x2000u;
    } else if (height < (int16_t)(uint16_t)(0u - sor3_r16(object + 0xFEu))) {
        speed += 0x2000u;
    } else {
        speed = (speed & 0x80000000u) != 0u ? speed + 0x2000u : speed - 7813u;
        if (speed <= 0x2000u) speed = 0u - (speed << 4);
    }
    sor3_w32(object + 0x90u, speed);
    const uint32_t next = sor3_r32(object + 0x3Cu) + speed;
    sor3_w32(object + 0x3Cu, (next & 0x80000000u) != 0u ? next : 0u);
}

/* @routine $01F638
 * Go on to the right until far off the screen, then come from above. */
void sor3_foe_1f638(uint32_t object) {
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    const uint16_t camera = sor3_r16(CAMERA_X);
    if ((int16_t)(uint16_t)(sor3_r16(object + 0x40u) - camera) < 0x180) return;
    sor3_w16(object, 0x50u);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w16(object + 0x40u, (uint16_t)(camera + 0x110u));
    sor3_w32(object + 0x3Cu, 0xFF000000u);
    sor3_w32(object + 0x4Cu, 0x20000u);
}

/* @routine $01F682
 * Come down to the height $40. */
void sor3_foe_1f682(uint32_t object) {
    const uint32_t height = sor3_r32(object + 0x3Cu) + sor3_r32(object + 0x4Cu);
    sor3_w32(object + 0x3Cu, height);
    if ((int32_t)height < -0x400000) return;
    sor3_w16(object, 0x52u);
    sor3_w16(object + 0xD0u, 0xB4u);
    sor3_w32(object + 0xFCu, 0x400044u);
}

/* @routine $01FDB8
 * Lift an enemy and the other object with him. */
void sor3_foe_lift(uint32_t object, uint32_t other, uint32_t by) {
    sor3_w32(object + 0x3Cu, sor3_r32(object + 0x3Cu) + by);
    const uint32_t height = sor3_r32(other + 0x3Cu) + by;
    sor3_w32(other + 0x3Cu, height);
    sor3_w32(other + 6u, sor3_r32(other + 0x44u) + height);
}
