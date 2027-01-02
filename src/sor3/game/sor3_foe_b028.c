/* States of four kinds of enemy and of their parts. +$00 is an object's state, +$0E its frame
 * (bit 0: looks right), +$3C its height, +$40 and +$44 its place, +$48 and +$4C its speeds,
 * +$CE a step within the state, +$D0 a time, +$DF the level. */
#include "sor3_b028.h"
#include "sor3_b001.h"
#include "sor3_b002.h"
#include "sor3_b004.h"
#include "sor3_b011.h"

enum { NOISE = 0xFFF676 };

static void set_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }
static void clear_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) & (uint8_t)~bits); }
static void frame(uint32_t object, uint16_t now) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | now);
}
static void add(uint32_t at, uint16_t by) { sor3_w16(at, (uint16_t)(sor3_r16(at) + by)); }
/* One down; true below 0. */
static bool run_out(uint32_t at) {
    add(at, 0xFFFFu);
    return (sor3_r16(at) & 0x8000u) != 0u;
}
/* The sixth level is the last. */
static uint32_t level(uint32_t object) {
    const uint32_t n = sor3_r8(object + 0xDFu);
    return n > 5u ? 5u : n;
}

/* A line of colours for each of the borders; the first is no colours but code, as it stands there. */
SOR3_ADDR(k_rage_colours, 0x018D12, 0x019B64, 0x018D12);

/* @routine $018CD8
 * Another line of colours, and +$CC on his speed, when his energy, $34 for each that he has left,
 * comes under another of the six borders at +$B0. */
bool sor3_foe_colours_18cd8(uint32_t object, sor3_seen_t *seen) {
    const uint8_t rest = sor3_r8(object + 0x6Cu);
    const uint16_t energy = (uint16_t)(0x34u * sor3_r16(object + 0x8Au) + ((rest & 0x80u) != 0u ? 0u : rest));
    uint32_t n = 0u;
    while (n < 6u && energy < sor3_r16(object + 0xB0u + 2u * n)) n++;
    seen->way = (uint16_t)(5u - n);
    seen->x = (uint16_t)n;
    if (n == 6u || n == sor3_r8(object + 0xBCu)) return false;
    sor3_w8(object + 0xBCu, (uint8_t)n);
    seen->x = (uint16_t)(n << 5);
    sor3_copy32(SOR3_ED(k_rage_colours) + 32u * n, 0xFFFA20u);
    add(object + 0xAEu, sor3_r8(object + 0xCCu));
    return true;
}

/* @routine $019584
 * The same sound every 19 frames. */
void sor3_noise_19584(void) {
    if (!run_out(NOISE)) return;
    sor3_w16(NOISE, 0x12u);
    sor3_sound_queue(0x392u);
}

/* How fast he goes up. */
SOR3_ADDR(k_leap, 0x01A5C2, 0x01B3F8, 0x01A5C2);

/* @routine $01A5C6
 * A leap. If somebody takes hold of him he is put beside him (+$60); once the
 * line he is drawn at (+$06) is under -$40 he is gone, and the object at $FFE200 too. */
void sor3_foe_1a5c6(uint32_t object) {
    switch (sor3_index(0x01A5CEu, sor3_r16(object + 0xCEu), 2u, 3u)) {
    case 0u:
        if (!run_out(object + 0xD0u)) return;
        sor3_face_target_210bc(object);
        sor3_w32(object + 0x4Cu, sor3_be32(sor3_data(SOR3_ED(k_leap), 4u)));
        sor3_w32(object + 0x3Cu, 0u);
        add(object + 0xCEu, 2u);
        sor3_w8(0xFFF514, 1u);
        sor3_sound_queue(0xB00206u);
        frame(object, 4u);
        return;
    case 1u:
        if ((sor3_r8(object + 0x58u) & 0x10u) != 0u) {
            add(object + 0xCEu, 2u);
            const uint16_t x = sor3_r16(sor3_r16_address(object + 0x60u) + 0x40u);
            const bool right = (sor3_r8(object + 0x0Fu) & 1u) != 0u;
            sor3_w16(object + 0x40u, (uint16_t)(right ? x + 0x20u : x - 0x20u));
            frame(object, 0x40u);
            return;
        }
        if (sor3_r16(object + 0x18u) == 4u || sor3_r16(object + 0x18u) == 1u) return;
        sor3_w32(object + 0x4Cu, sor3_r32(object + 0x4Cu) + 0x4000u);
        sor3_w32(object + 0x3Cu, sor3_r32(object + 0x3Cu) + sor3_r32(object + 0x4Cu));
        return;
    default:
        if ((int16_t)sor3_r16(object + 6u) >= -0x40) return;
        sor3_object_end_21572(0xFFFFE200u);
        sor3_object_end_21572(object);
        return;
    }
}

/* By the time +$68: how much higher or lower it goes, in eighths of 1/8192 of a dot. */
SOR3_ADDR(k_sway, 0x01BA6E, 0x01C872, 0x01BA6E);

/* @routine $01BA18
 * A part goes along with the one at +$70, as long as he is there, and sways up and down. */
void sor3_part_sway_1ba18(uint32_t object) {
    const uint32_t with = sor3_r16_address(object + 0x70u);
    if (sor3_r16(with) == 0u) {
        sor3_object_end_21572(object);
        return;
    }
    const uint32_t time = (uint32_t)(int16_t)sor3_r16(object + 0x68u);
    const uint16_t step = sor3_be16(sor3_data(SOR3_ED(k_sway) + time, 2u));
    add(object + 0x68u, 2u);
    uint32_t up = (uint32_t)(int16_t)step << 3;
    const uint32_t more = sor3_r16(object + 0x4Cu);
    up = (step & 0x8000u) != 0u ? up - more : up + more;
    sor3_w32(object + 0x3Cu, sor3_r32(object + 0x3Cu) + up);
    const uint32_t aside = sor3_r16(object + 0x48u);
    const bool right = (sor3_r8(with + 0x0Fu) & 1u) != 0u;
    sor3_w32(object + 0x50u, sor3_r32(object + 0x50u) + sor3_r32(with + 0x72u) + (right ? aside : 0u - aside));
}

/* Six bytes a level: the speed, and how many times in 100 he does something. */
SOR3_ADDR(k_levels_1cf80, 0x01CF80, 0x01DD7E, 0x01CF80);
SOR3_ADDR(k_levels_1cec0, 0x01CEC0, 0x01DCBE, 0x01CEC0);

/* @routine $01CD92
 * The start of a kind; in the stage 4 (from 0) it is the boss and waits. */
void sor3_foe_1cd92(uint32_t object) {
    sor3_w8(object + 0x1Eu, (sor3_r8(object + 0x1Eu) & 0x7Fu) | 4u);
    sor3_w16(object + 0x30u, 4u);
    if (sor3_r16(0xFFFB04) != 4u) {
        sor3_w16(object + 0xCCu, 0u);
        const uint8_t *const values = sor3_data(SOR3_ED(k_levels_1cf80) + 6u * level(object), 5u);
        const uint32_t speed = sor3_be32(values);
        const uint8_t often = values[4];
        sor3_w32(object + 0xE0u, speed);
        sor3_w8(object + 0xE4u, often);
        const bool right = (sor3_r8(object + 0x0Fu) & 1u) != 0u;
        sor3_w32(object + 0x48u, right ? speed : 0u - speed);
        sor3_w16(object + 0xD2u, right ? 2u : 6u);
        clear_bits(object + 0xB2u, 0x09u);
        if ((sor3_random() & 0xFFFFu) / 655u < often) {
            set_bits(object + 0xB2u, 8u);
            sor3_w16(object + 0xD0u, 0x14u);
        }
        sor3_w32(object + 0xB6u, 0u);
        sor3_w16(object, 0x38u);
        frame(object, 2u);
        sor3_w16(object + 0xDCu, 0u);
        set_bits(object + 0x58u, 0x80u);
        return;
    }
    for (uint32_t i = 0u; i < 30u; i += 2u) sor3_w16(object + 0xB0u + i, 0u);
    const uint8_t *const values = sor3_data(SOR3_ED(k_levels_1cec0) + 32u * level(object), 32u);
    for (uint32_t i = 0u; i < 32u; i++) sor3_w8(object + 0xE0u + i, values[i]);
    set_bits(object + 0xDEu, 0x14u);
    set_bits(object + 0xB2u, 1u);
    clear_bits(object + 0x1Eu, 0x90u);
    sor3_w8(object + 0x5Au, (sor3_r8(object + 0x5Au) & 0xF7u) | 0x80u);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0xB4u, sor3_r16(object + 0xFEu));
    clear_bits(object + 0x58u, 0x80u);
    sor3_w16(object, 0x42u);
    frame(object, 0x38u);
}

/* @routine $01D2A2
 * The boss comes down with the stage, gives his place to a copy of him ($FFEB80), takes it back
 * and begins. */
void sor3_foe_1d2a2(uint32_t object) {
    enum { COPY = 0xFFEB80, ROLL = 0xFFF674, STAGE_STEP = 0xFF886C };
    switch (sor3_index(0x01D2AAu, sor3_r16(object + 0xCEu), 2u, 6u)) {
    case 0u:
        if (sor3_r16(0xFF8894) != 0xB0u) return;
        (void)sor3_sound_request(1u);
        sor3_w16(object + 0x40u, 0xA0u);
        sor3_w16(object + 0x3Cu, 0x40u);
        sor3_w16(object + 0x44u, 0xFFC0u);
        set_bits(object + 0x1Eu, 0x10u);
        break;
    case 1u: {
        const uint32_t down = sor3_r32(0xFF889C);
        if (down != 0u) {
            sor3_w32(object + 0x44u, sor3_r32(object + 0x44u) - down);
            return;
        }
        sor3_w16(object + 0x0Au, sor3_r16(object + 0x0Au) & 0x7FFFu);
        sor3_w16(object + 0xD0u, 0x28u);
        break;
    }
    case 2u:
        if (!run_out(object + 0xD0u)) return;
        add(object + 0xCEu, 2u);
        sor3_w16(ROLL, 0x1910u);
        sor3_w16(STAGE_STEP, 4u);
        sor3_w16(object + 0xC2u, (uint16_t)COPY);
        for (uint32_t i = 0u; i < 0x80u; i += 4u) sor3_w32(COPY + i, sor3_r32(object + i));
        sor3_w16(COPY, 0x46u);
        sor3_w16(COPY + 0x0Cu, 0x94u);
        clear_bits(object + 0x1Eu, 0x10u);
        return;
    case 3u:
        if (sor3_r16(STAGE_STEP) != 0u) return;
        sor3_w16(ROLL, 0x1210u);
        (void)sor3_sound_request(1u);
        set_bits(object + 0x5Au, 8u);
        sor3_w16(object + 0xD0u, 4u);
        set_bits(object + 0x1Eu, 0x10u);
        sor3_object_end_21572(sor3_r16_address(object + 0xC2u));
        break;
    case 4u:
        if (!run_out(object + 0xD0u)) return;
        break;
    default:
        sor3_w16(object + 0xD0u, 0u);
        sor3_w16(object, 0x48u);
        frame(object, 0x3Au);
        return;
    }
    add(object + 0xCEu, 2u);
}

/* Tiles of his. */
SOR3_ADDR(k_tiles_1, 0x17EB3C, 0x17EBC6, 0x17EB3C);
SOR3_ADDR(k_tiles_2, 0x1A092E, 0x1A09B8, 0x1A092E);

/* @routine $01D3B2
 * The boss waits: +$D0 of 1 is to stand up once more, more than 1 to fetch his other tiles. */
void sor3_foe_1d3b2(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) != 0u) {
        set_bits(object + 0xDEu, 0x80u);
        frame(object, 0x38u);
    }
    const uint16_t what = sor3_r16(object + 0xD0u);
    if ((sor3_r16(object + 0x0Eu) & 0xFFFEu) == 0x3Au || what == 0u) return;
    if (what == 1u) {
        sor3_w16(object + 0xD0u, 0u);
        frame(object, 0x3Au);
        return;
    }
    sor3_w16(object + 0xD0u, 0x28u);
    sor3_w8(0xFFF523, 1u);
    sor3_w8(0xFFF508, 1u);
    sor3_w16(object, 0x16u);
    frame(object, 0x3Cu);
    clear_bits(object + 0x5Au, 0x80u);
    add(object + 0x44u, 0x40u);
    sor3_w16(object + 0x3Cu, 0u);
    sor3_nemesis(SOR3_ED(k_tiles_1), 0xFF2000u);
    sor3_nemesis(SOR3_ED(k_tiles_2), 0xFF6D00u);
}

/* @routine $01D45A */
void sor3_foe_1d45a(uint32_t object) {
    if (!run_out(object + 0xD0u)) return;
    sor3_w16(object, 0x18u);
    frame(object, 0x34u);
    sor3_sound_queue(0xFE0220u);
    sor3_w16(object + 0xC0u, 0x46u);
    sor3_w16(object + 0xD0u, 0x1Eu);
}

/* @routine $01D4C2
 * He changes: first now and then, then for good, and his other tiles go to the VDP piece by piece
 * ($FFF644). The sound comes again every 71 frames. */
void sor3_foe_1d4c2(uint32_t object) {
    if (run_out(object + 0xC0u)) {
        sor3_w16(object + 0xC0u, 0x46u);
        sor3_sound_queue(0xFE0220u);
    }
    if (!run_out(object + 0xD0u)) return;
    sor3_w16(object + 0xD0u, 0u);
    if (!run_out(object + 0xD4u)) {
        frame(object, (sor3_r8(0xFFF609) & 1u) != 0u ? 6u : 0x34u);
        return;
    }
    sor3_w16(object + 0xD4u, 0u);
    frame(object, 6u);
    if ((sor3_r8(sor3_r16_address(object + 0xB0u) + 0x1Eu) & 1u) == 0u) return;
    sor3_w16(object + 0xD0u, 0x1Eu);
    sor3_w16(0xFFF644, 0x15u);
    sor3_w16(0xFFF646, 0x500u);
    sor3_w32(0xFFF648, 0x00FF2000u);
    sor3_w16(0xFFF64C, 0x3460u);
    sor3_w16(0xFFF64E, 0xA0u);
    sor3_w16(object, 0x1Cu);
}

/* @routine $01D574
 * @routine $01D900
 * Gone when its frames are over. */
void sor3_object_last_frame(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) != 0u) sor3_object_end_21572(object);
}

/* By +$70 of the one that it goes along with. */
SOR3_ADDR(k_held_frames, 0x01D8AA, 0x01E6A8, 0x01D8AA);

/* @routine $01D880
 * A part is where the one at +$74 is, and gone with him. */
void sor3_part_held_1d880(uint32_t object) {
    const uint32_t with = sor3_r16_address(object + 0x74u);
    sor3_w32(object + 0x40u, sor3_r32(with + 0x40u));
    sor3_w32(object + 0x44u, sor3_r32(with + 0x44u));
    if (sor3_r16(with) == 0u) sor3_object_end_21572(object);
    const uint32_t way = (uint32_t)(int16_t)(uint16_t)(2u * sor3_r16(with + 0x70u));
    sor3_w16(object + 0x0Eu, sor3_be16(sor3_data(SOR3_ED(k_held_frames) + way, 2u)));
}

/* @routine $01DBEC */
void sor3_object_time_1dbec(uint32_t object) {
    if (run_out(object + 0x68u)) sor3_object_end_21572(object);
}

/* @routine $01DD24 */
bool sor3_near_1dd24(uint32_t object, sor3_seen_t *seen) {
    (void)sor3_target_219f4(object, seen);
    const int16_t x = (int16_t)sor3_r16(object + 0x40u);
    const uint16_t camera = sor3_r16(0xFFF710);
    return seen->apart < 0x40u && (int16_t)(uint16_t)(camera + 0x20u) <= x && (int16_t)(uint16_t)(camera + 0x120u) >= x;
}

/* @routine $01DE88
 * Which way the one at +$74 is, by eighths of a turn: 0 straight up, 2 to the right, 4 straight down.
 * If he is no more than $10 aside the way stays what it was (+$70), so straight up (0) never comes
 * out, and 4 only if he is not there any more. */
uint16_t sor3_way_1de88(uint32_t object, sor3_seen_t *seen) {
    seen->who = sor3_r16_address(object + 0x74u);
    if (!sor3_look_21a64(object, seen->who, seen)) return 4u;
    if (seen->x <= 0x10u) return sor3_r16(object + 0x70u);
    const bool right = (seen->way & 1u) != 0u;
    if (seen->y <= 8u) return right ? 2u : 6u;
    if ((seen->way & 2u) != 0u) return right ? 3u : 5u;
    return right ? 1u : 7u;
}

/* By level: how long the second of two ways to hover lasts, in 16 frames. */
SOR3_ADDR(k_hover_times, 0x01E65A, 0x01F458, 0x01E65A);

/* @routine $01E624
 * He changes between two ways to hover. */
void sor3_foe_1e624(uint32_t object) {
    if (!run_out(object + 0x9Au)) return;
    sor3_w16(object + 0x9Au, 0x100u);
    sor3_w8(object + 0x9Cu, sor3_r8(object + 0x9Cu) ^ 1u);
    if ((sor3_r8(object + 0x9Cu) & 1u) == 0u) {
        sor3_foe_1e3ce(object);
        return;
    }
    sor3_w32(object + 0xFCu, 4u);
    const uint32_t time = *sor3_data(SOR3_ED(k_hover_times) + sor3_r8(object + 0xDFu), 1u);
    sor3_w16(object + 0x9Au, (uint16_t)(time << 4));
}

/* @routine $01F6AC
 * He hovers until his time is over, then begins again. */
void sor3_foe_1f6ac(uint32_t object) {
    add(object + 0xD0u, 0xFFFFu);
    if (sor3_r16(object + 0xD0u) != 0u) {
        sor3_foe_hover(object);
        return;
    }
    sor3_w16(object, 2u);
    frame(object, 0u);
    set_bits(object + 0x58u, 0x80u);
    clear_bits(object + 0xDEu, 1u);
    sor3_foe_1e3ce(object);
}
