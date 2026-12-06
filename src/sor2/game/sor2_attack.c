/*
 * Attack boxes (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_KIND = 0x0Cu,     /* word: the object kind, an offset into ATTACK_TABLE */
    OBJ_ANIM = 0x0Eu,     /* word: the animation; bit 0: faces left */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_ATTACK_Z = 0x28u, /* word: the attack's height */
    OBJ_ATTACK_X = 0x62u, /* word: the attack's reach in X */
    OBJ_ATTACK_Y = 0x64u, /* word: the attack's reach in depth */
    ATTACK_TABLE = 0x004940u, /* per kind: a word offset to its animation table */
};

static int32_t sext16(uint16_t v) { return (int16_t)v; }
static uint16_t sext8(uint8_t v) { return (uint16_t)(int16_t)(int8_t)v; }

/*
 * @routine $0048E6
 *
 * The attack box of `self` (A2) for its current animation frame. The
 * kind +$0C picks a table at ATTACK_TABLE + kind + (signed word there);
 * its word at (+$0E & $FFFE) - $30 is the animation's entry, 0 for none.
 * With an entry, e = entry + (+$0E & $FFFE) + 4 * frame +$18 (16 bits)
 * and the four bytes at table + e - $34: X reach (doubled), depth reach,
 * height, and the hit sound's low byte (request $0200 | byte, $0400 |
 * byte from $20 up). Without one, both reaches are 0 and the height is
 * the caller's D3.B (`d3`, which $004CC0's and $004FB4's callers leave).
 * The reaches and height go to +$62, +$64 and +$28, sign-extended.
 * Callers ($004CC0, $004FB4) read D1.W | D2.W (the reaches) and, when
 * that is nonzero, D7.W (the hit sound); nothing else.
 */
sor2_attack_t sor2_attack_box(uint32_t self, uint8_t d3) {
    const uint32_t kind_at = (uint32_t)((int32_t)ATTACK_TABLE + sext16(sor2_r16(self + OBJ_KIND)));
    const uint32_t table = (uint32_t)((int32_t)kind_at + sext16(sor2_be16(sor2_data(kind_at, 2u))));
    const uint16_t anim = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0xFFFEu);
    uint16_t entry = sor2_be16(sor2_data((uint32_t)((int32_t)table + sext16(anim) - 0x30), 2u));
    sor2_attack_t r = {0u, 0u, 0u};
    uint8_t z = d3;
    if (entry != 0u) {
        entry = (uint16_t)(entry + anim + (uint16_t)(sor2_r16(self + OBJ_FRAME) * 4u));
        const uint8_t *box = sor2_data((uint32_t)((int32_t)table + sext16(entry) - 0x34), 4u);
        r.reach_x = (uint16_t)(sext8(box[0]) * 2u);
        r.reach_y = sext8(box[1]);
        z = box[2];
        r.hit_sound = (uint16_t)(box[3] < 0x20u ? 0x0200u | box[3] : 0x0400u | box[3]);
    }
    sor2_w16(self + OBJ_ATTACK_X, r.reach_x);
    sor2_w16(self + OBJ_ATTACK_Y, r.reach_y);
    sor2_w16(self + OBJ_ATTACK_Z, sext8(z));
    return r;
}

/*
 * @routine $00F81A
 *
 * The tail of the depth test $00F800, entered by its fall-through: with
 * `d` (D1.W) the depth distance and `half_a`, `half_b` (D2.W, D3.W) the two
 * half depths, true (the original's C set) unless d > 2 * (half_a +
 * half_b) as signed words. $00F800's caller ($00F75C) reads C alone.
 */
bool sor2_depth_within(uint16_t d, uint16_t half_a, uint16_t half_b) {
    const uint16_t limit = (uint16_t)(half_a * 2u + half_b * 2u);
    return (int16_t)d <= (int16_t)limit;
}
