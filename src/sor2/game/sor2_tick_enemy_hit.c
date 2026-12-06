/*
 * An enemy's attack against the two players (M2.2b): the counterpart of
 * the players' hit test $004CBE.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER_SIZE = 0x100u,
    OBJ_X = 0x02u,          /* word: X */
    OBJ_Y = 0x06u,          /* word: Y */
    OBJ_FACING = 0x0Fu,     /* bit 0: faces left */
    OBJ_FRAME_TIMER = 0x16u, /* word */
    OBJ_DEPTH = 0x24u,      /* word: the shadow's Y */
    OBJ_ATTACK_Z = 0x28u,   /* word: the attack's power; bit 15 knocks down */
    OBJ_FLAGS_48 = 0x48u,   /* bit 0: a special hit */
    OBJ_FLAGS_49 = 0x49u,   /* bit 0 side, 1 hit made, 2 hit, 3 hitting, 6 knocked down, 7 in play */
    OBJ_FREEZE = 0x4Au,     /* byte: hit-stop frames */
    OBJ_TIMER_50 = 0x50u,   /* word: nonzero, cannot be hit */
    OBJ_HEIGHT = 0x5Eu,     /* word: height above the ground */
    OBJ_ATTACK_X = 0x62u,   /* word: the attack's reach in X */
    OBJ_ATTACK_Y = 0x64u,   /* word: the attack's reach in depth */
    OBJ_HALF_W = 0x66u,     /* word: half the width */
    OBJ_TALL = 0x68u,       /* word: the height */
    OBJ_SPARK = 0x6Cu,      /* word */
    OBJ_SPARK_X = 0x6Eu,    /* word */
    OBJ_SPARK_Y = 0x70u,    /* word */
    OBJ_HOLDING = 0x86u,    /* long */
    OBJ_HELD_BY = 0x8Au,    /* long */
    OBJ_DAMAGE = 0x8Eu,     /* word */
    SOUND_SPECIAL_HIT = 0x042Au,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }

/*
 * @routine $004FB2
 *
 * The attack of `self` (A2) against the players. Its attack box comes from
 * $0048E6 (with the caller's D3.B, `d3`). With a box, each player
 * ($FFEF00, $FFF000) in play (+$49 bit 7, +$50 clear) that overlaps self
 * in depth ($0053EA) is tested: the box spans X + reach (or X - reach as
 * it faces, the hit side in +$49 bit 0) and must reach into the player's
 * width (+$66 each side, BMI and BPL tests); in height, Y - depth reach
 * must lie between the player's top (+$24 + +$5E, less half +$68 when off
 * the ground) and +$24 + +$5E - +$68. A hit player gets the side, bit 2,
 * hit-stop (+$28 & $7F) / 4 + 4 (at most 8) in +$16 and +$4A, bit 6 for a
 * knock-down power, damage +$8E = power & $7F; self gets bit 3, the spark
 * ($0303, $0703 above power 8, $0B03 and sound $042A when the player's
 * +$48 bit 0 is set; else the box's hit sound) at its reach, and the two
 * are linked (+$86, +$8A). A target self holds, or that holds self, is
 * skipped once self has +$49 bit 1. After any hit self freezes for the
 * last hit's frames and gets +$49 bit 1. Its callers ($00F04E and others)
 * read no register it leaves.
 */
void sor2_enemy_hit_test(uint32_t self, uint8_t d3) {
    const sor2_attack_t box = sor2_attack_box(self, d3);
    if ((box.reach_x | box.reach_y) == 0u) return;
    uint16_t last = 0u; /* the original's D4, its low byte 0 (SF) until a hit */
    for (uint32_t k = 0; k < 2u; k++) {
        const uint32_t other = PLAYER1 + k * PLAYER_SIZE;
        if (sor2_r16(other + OBJ_TIMER_50) != 0u || (sor2_r8(other + OBJ_FLAGS_49) & 0x80u) == 0u ||
            !sor2_depth_overlap(self, other)) {
            continue;
        }
        uint16_t reach = sor2_r16(self + OBJ_ATTACK_X);
        uint8_t side = sor2_r8(other + OBJ_FLAGS_49);
        uint16_t start;
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) {
            side |= 0x01u;
            start = 0u;
            if ((reach & 0x8000u) != 0u) {
                reach = (uint16_t)(0u - reach);
                start = reach;
                side &= (uint8_t)~0x01u;
            }
        } else {
            side &= (uint8_t)~0x01u;
            start = reach;
            if ((reach & 0x8000u) != 0u) {
                reach = (uint16_t)(0u - reach);
                start = 0u;
                side |= 0x01u;
            }
        }
        start = (uint16_t)(start + sor2_r16(self + OBJ_X));
        const uint16_t half = sor2_r16(other + OBJ_HALF_W);
        const uint16_t into = (uint16_t)(start - (uint16_t)(sor2_r16(other + OBJ_X) - half));
        if ((into & 0x8000u) != 0u) continue;
        if (((uint16_t)(into - (uint16_t)(half * 2u + reach)) & 0x8000u) == 0u) continue;

        const uint16_t y = (uint16_t)(sor2_r16(self + OBJ_Y) - sor2_r16(self + OBJ_ATTACK_Y));
        const uint16_t base = (uint16_t)(sor2_r16(self + OBJ_DEPTH) + sor2_r16(other + OBJ_HEIGHT));
        uint16_t top = base;
        if (sor2_r16(other + OBJ_HEIGHT) != 0u) top = (uint16_t)(top - (uint16_t)(sor2_r16(other + OBJ_TALL) >> 1));
        if ((int16_t)y > (int16_t)top) continue;
        if ((int16_t)y < (int16_t)(uint16_t)(base - sor2_r16(other + OBJ_TALL))) continue;

        sor2_w8(other + OBJ_FLAGS_49, side);
        if ((sor2_r32(self + OBJ_HOLDING) == other || sor2_r32(other + OBJ_HELD_BY) == self) &&
            (sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) {
            continue;
        }
        or8(other + OBJ_FLAGS_49, 0x04u);
        last = (uint16_t)(((sor2_r16(self + OBJ_ATTACK_Z) & 0x7Fu) >> 2) + 4u);
        if (last > 8u) last = 8u;
        sor2_w16(other + OBJ_FRAME_TIMER, (uint16_t)(sor2_r16(other + OBJ_FRAME_TIMER) + last));
        sor2_w8(other + OBJ_FREEZE, (uint8_t)last);
        or8(self + OBJ_FLAGS_49, 0x08u);
        const uint16_t z = sor2_r16(self + OBJ_ATTACK_Z);
        if ((z & 0x8000u) != 0u) or8(other + OBJ_FLAGS_49, 0x40u);
        const uint16_t damage = (uint16_t)(z & 0x7Fu);
        sor2_w16(self + OBJ_SPARK, damage > 8u ? 0x0703u : 0x0303u);
        sor2_w16(other + OBJ_DAMAGE, damage);
        sor2_w16(self + OBJ_SPARK_X, sor2_r16(self + OBJ_ATTACK_X));
        sor2_w16(self + OBJ_SPARK_Y, sor2_r16(self + OBJ_ATTACK_Y));
        uint16_t sound = box.hit_sound;
        if ((sor2_r8(other + OBJ_FLAGS_48) & 0x01u) != 0u) {
            sor2_w16(self + OBJ_SPARK, 0x0B03u);
            sound = SOUND_SPECIAL_HIT;
        }
        sor2_sound_request(sound);
        sor2_w32(self + OBJ_HOLDING, other);
        sor2_w32(self + OBJ_HELD_BY, 0u);
        sor2_w32(other + OBJ_HELD_BY, self);
        sor2_w32(other + OBJ_HOLDING, 0u);
        if (sor2_r16(other + OBJ_HEIGHT) != 0u) or8(other + OBJ_FLAGS_49, 0x40u);
    }
    if ((uint8_t)last == 0u) return;
    sor2_w16(self + OBJ_FRAME_TIMER, (uint16_t)(sor2_r16(self + OBJ_FRAME_TIMER) + last));
    sor2_w8(self + OBJ_FREEZE, (uint8_t)last);
    or8(self + OBJ_FLAGS_49, 0x02u);
}
