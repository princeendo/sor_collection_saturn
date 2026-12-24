/* Batch 70: what the enemies of the street do near their target. */
#include "sor1_game.h"

static bool faces_left(uint32_t enemy) { return (sor1_r8(enemy + 9u) & 2u) != 0u; }

/* Set `bits` of the flags at +$31; whether they were all clear before. */
static bool once(uint32_t enemy, uint8_t bits) {
    const uint8_t flags = sor1_r8(enemy + 0x31u);
    sor1_w8(enemy + 0x31u, flags | bits);
    return (flags & bits) == 0u;
}

static uint32_t target_of(uint32_t enemy) { return 0xFF0000u | sor1_r16(enemy + 0x42u); }

/* @routine $00E102
 * State $A when the target (+$42) is in an enemy's reach: box $12, or $13 to the left. */
bool sor1_enemy_reaches(uint32_t enemy) {
    if (!sor1_target_meets(enemy, faces_left(enemy) ? 0x13u : 0x12u)) return false;
    sor1_w16(enemy + 0x30u, 0x0A00u);
    return true;
}

/* @routine $00E0EC
 * State 7 when the target is less than $30 pixels away in X, else sor1_enemy_reaches().
 * Whether the state is new. */
bool sor1_enemy_near(uint32_t enemy) {
    const uint16_t apart = (uint16_t)(sor1_r16(target_of(enemy) + 0x10u) - sor1_r16(enemy + 0x10u));
    if ((int16_t)((apart & 0x8000u) != 0u ? 0u - apart : apart) >= 0x30) return sor1_enemy_reaches(enemy);
    sor1_w16(enemy + 0x30u, 0x0700u);
    return true;
}

/* @routine $00E20A
 * An enemy goes to a place by its target. At first it chooses the place, moved at random, and
 * its speed and frame time, by its X; type $27 has numbers of its own. Then it walks, and at
 * frame 1, once it has had another frame, takes a state by the frame count ($FFFB09). The target in its reach
 * comes first, but not for type $27. */
void sor1_enemy_go(uint32_t enemy) {
    const bool own = sor1_r8(enemy) == 0x27u;
    if (once(enemy, 1u)) {
        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w8(enemy + 0x0Au, 1u);
        const uint32_t by = (sor1_random() & 0x0Fu) * 2u;
        sor1_w8(enemy + 0x50u, sor1_data((own ? 0x0102F2u : 0x01033Au) + (sor1_r8(0xFFFB09u) & 7u), 1u)[0]);
        const uint8_t *off = sor1_data(0x01031Au + by, 2u);
        uint16_t x;
        sor1_place_by_target(enemy, &x);
        sor1_w16(enemy + 0x60u, (uint16_t)(sor1_r16(enemy + 0x60u) + (uint32_t)(int32_t)(int8_t)off[0]));
        sor1_w16(enemy + 0x62u, (uint16_t)(sor1_r16(enemy + 0x62u) + (uint32_t)(int32_t)(int8_t)off[1]));
        const uint8_t *pace = sor1_data((own ? 0x0102FAu : 0x010342u) + (sor1_r16(enemy + 0x10u) & 3u) * 4u, 4u);
        sor1_w16(enemy + 0x64u, sor1_be16(pace));
        sor1_w16(enemy + 0x0Cu, sor1_be16(pace + 2));
        (void)sor1_go_to_place(enemy);
    }
    uint8_t kind;
    if (sor1_enemy_hit(enemy, &kind) < 0) return;
    if (!own && sor1_enemy_reaches(enemy)) return;
    if (sor1_r8(enemy + 0x0Au) != 1u) {
        (void)once(enemy, 8u);
    } else if ((sor1_r8(enemy + 0x31u) & 8u) != 0u) {
        const uint32_t next = (own ? 0x01030Au : 0x010352u) + (sor1_r8(0xFFFB09u) & 7u) * 2u;
        sor1_w16(enemy + 0x30u, sor1_be16(sor1_data(next, 2u)));
        return;
    }
    (void)sor1_enemy_walk(enemy);
}

/* @routine $00E7B0
 * Whether an enemy that wants to seize its target has a new state: $D when the target is
 * knocked into the air (its state $5C), one of sor1_enemy_hit()'s, or $C when its blow meets a player that
 * holds nobody at less than 8 pixels in height: that one's +$7D is 2 then. Else a player it
 * meets gets its +$7D back, and +$7E its own +$4C. */
bool sor1_enemy_seizes(uint32_t enemy) {
    if ((sor1_r8(target_of(enemy) + 0x30u) & 0xFEu) == 0x5Cu) {
        sor1_w16(enemy + 0x30u, 0x0D00u);
        return true;
    }
    uint8_t kind;
    const int8_t hit = sor1_enemy_hit(enemy, &kind);
    if (hit <= 0) return hit < 0;
    const uint32_t player = 0xFF0000u | sor1_r16(enemy + 0x3Eu);
    const uint16_t held = sor1_r16(player + 0x4Cu);
    const uint16_t apart = (uint16_t)(sor1_r16(player + 0x18u) - sor1_r16(enemy + 0x18u));
    if (held == 0u && (uint16_t)((apart & 0x8000u) != 0u ? 0u - apart : apart) < 8u) {
        sor1_w8(player + 0x7Du, 2u);
        sor1_w16(enemy + 0x30u, 0x0C00u);
        return true;
    }
    sor1_w8(player + 0x7Du, kind);
    sor1_w16(player + 0x7Eu, held);
    sor1_w8(player + 0x7Cu, 0u);
    return false;
}

/* The way in depth an enemy goes around its target first: whether it is up the screen. */
static bool goes_up(uint32_t enemy, uint32_t target) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    if (stage == 5u) return false;
    if (stage == 6u) return (int16_t)sor1_r16(enemy + 0x10u) >= 0x388;
    if (stage == 3u) return true;
    return sor1_r8(enemy) != 0x24u && (int16_t)sor1_r16(target + 0x14u) >= 0x38;
}

/* @routine $00DBCC
 * An enemy goes around its target. First in depth, to $18 or $58. Begun again within 7
 * frames (+$6C), which +$6E counts, it goes the other way every other time, and faster from 5 and
 * from $10 such times. Then in X, at paces and for times at random, until it is $50 pixels past the
 * target: state 1. Type
 * $24 seizes on its way (sor1_enemy_seizes()). */
void sor1_enemy_around(uint32_t enemy) {
    const uint8_t type = sor1_r8(enemy);
    uint32_t target = target_of(enemy);
    if (once(enemy, 1u)) {
        if (type != 0x20u && type != 0x23u) (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 0x0Cu, 0x0401u);
        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);
        const bool right_of = (int16_t)sor1_r16(enemy + 0x10u) >= (int16_t)sor1_r16(target + 0x10u);
        sor1_w8(enemy + 0x31u, (uint8_t)((sor1_r8(enemy + 0x31u) & 0xFBu) | (right_of ? 4u : 0u)));
        sor1_w32(enemy + 0x1Cu, 0u);
        const uint8_t again = sor1_r8(enemy + 0x6Eu);
        const uint32_t speed = again >= 0x10u ? 0x000D0000u : again >= 5u ? 0x000A0000u : 0x00030000u;
        const uint16_t now = sor1_r16(0xFFFB08u);
        bool up = goes_up(enemy, target);
        if ((uint16_t)(now - sor1_r16(enemy + 0x6Cu)) < 7u) {
            if ((again & 1u) == 0u) up = !up;
            sor1_w8(enemy + 0x6Eu, (uint8_t)(again + 1u));
        } else {
            sor1_w8(enemy + 0x6Eu, 0u);
        }
        sor1_w32(enemy + 0x20u, up ? 0u - speed : speed);
        sor1_w16(enemy + 0x6Cu, now);
    }
    uint8_t kind;
    if (type == 0x24u ? sor1_enemy_seizes(enemy) : sor1_enemy_hit(enemy, &kind) < 0) return;
    sor1_face_target(enemy);
    if ((sor1_r8(enemy + 0x31u) & 2u) == 0u) {
        const int16_t z = (int16_t)sor1_r16(enemy + 0x14u);
        if ((sor1_r8(enemy + 0x20u) & 0x80u) != 0u ? z >= 0x18 : z <= 0x58) {
            (void)sor1_enemy_walk(enemy);
            return;
        }
        (void)once(enemy, 2u);
        sor1_w8(enemy + 0x50u, 0u);
    }
    const uint8_t left = sor1_r8(enemy + 0x50u);
    if (left == 0u) {
        sor1_w8(enemy + 0x50u, sor1_data(0x01033Au + (sor1_random() & 3u), 1u)[0]);
        const uint8_t *pace = sor1_data(0x00DD68u + (sor1_random() & 3u) * 4u, 4u);
        const uint32_t speed = (uint32_t)sor1_be16(pace) << 8;
        sor1_w32(enemy + 0x1Cu, (sor1_r8(enemy + 0x31u) & 4u) != 0u ? 0u - speed : speed);
        sor1_w16(enemy + 0x0Cu, sor1_be16(pace + 2));
        return;
    }
    sor1_w8(enemy + 0x50u, (uint8_t)(left - 1u));
    target = sor1_r16(target + 0x10u);
    const bool leftward = (sor1_r8(enemy + 0x1Cu) & 0x80u) != 0u;
    const bool beyond = (int16_t)(uint16_t)(leftward ? target - 0x50u : target + 0x50u) > (int16_t)sor1_r16(enemy + 0x10u);
    if (leftward == beyond) sor1_w16(enemy + 0x30u, 0x0100u);
    else (void)sor1_enemy_walk_x(enemy);
}
