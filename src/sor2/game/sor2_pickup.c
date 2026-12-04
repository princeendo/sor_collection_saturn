/*
 * A player picking up an item: food, a money bag, a 1-up or a weapon
 * (M2.2b).
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_X = 0x02u,          /* word: the screen X */
    OBJ_KIND = 0x0Cu,       /* word: the item */
    OBJ_ANIM = 0x0Eu,       /* word */
    OBJ_1E = 0x1Eu,         /* byte */
    OBJ_POS_X = 0x20u,      /* long */
    OBJ_POS_Y = 0x24u,      /* long */
    OBJ_FLAGS_32 = 0x32u,   /* bit 7: an item; bit 0: carried, or carrying; bit 1 */
    OBJ_LINKED = 0x34u,     /* long: the weapon carried, or its carrier */
    OBJ_WEAPON = 0x38u,     /* word: the weapon's kind */
    OBJ_FLAGS_49 = 0x49u,   /* bit 7: in play */
    OBJ_SPEED_5A = 0x5Au,   /* long */
    OBJ_HEIGHT = 0x5Eu,     /* word (long at +$5E: cleared when dropped) */
    OBJ_HALF_WIDTH = 0x66u, /* word */
    OBJ_72 = 0x72u,         /* word: a weapon's uses left */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_LIVES = 0x82u,      /* word */
    ITEM_FIRST = 0xFFFFF700u, /* the six objects $FFF700-$FFF9FF, $80 apart */
    ITEM_COUNT = 6u,
    ITEM_SIZE = 0x80u,
    HEALTH_FULL = 0x68u,
    POINTS_1000 = 0x004B13u, /* the end of three BCD bytes 00 10 00 */
    POINTS_5000 = 0x004B17u, /* 00 50 00 */
};

static void clear_bit8(uint32_t addr, uint8_t bit) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bit)); }
static void set_bit8(uint32_t addr, uint8_t bit) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bit)); }

/* The item $8C-$94 taken: the arm of the original's jump table at $004A0E
 * ($004A98, $004AAE, $004AC4, $004ADA, $004AFC; reached only from there).
 * @inside $004A98 @inside $004AAE @inside $004AC4 @inside $004ADA @inside $004AFC */
static void take_item(uint32_t self, uint16_t kind) {
    switch (kind) {
    case 0x8Cu:
        sor2_add_score(self, POINTS_1000);
        sor2_sound_request(0x0429u);
        break;
    case 0x8Eu:
        sor2_add_score(self, POINTS_5000);
        sor2_sound_request(0x0429u);
        break;
    case 0x90u:
        sor2_w16(self + OBJ_LIVES, (uint16_t)(sor2_r16(self + OBJ_LIVES) + 1u));
        sor2_draw_lives(self);
        sor2_sound_request(0x0428u);
        break;
    case 0x92u: {
        const uint16_t health = (uint16_t)(sor2_r16(self + OBJ_HEALTH) + 0x20u);
        sor2_w16(self + OBJ_HEALTH, health);
        if (health > HEALTH_FULL) sor2_w16(self + OBJ_HEALTH, HEALTH_FULL);
        sor2_sound_request(0x0427u);
        break;
    }
    default: /* $94 (an odd kind is an address error in the original) */
        sor2_w16(self + OBJ_HEALTH, HEALTH_FULL);
        sor2_sound_request(0x0427u);
        break;
    }
}

/*
 * @routine $00497C
 *
 * The first of the six objects at $FFF700 that the player `self` (A2)
 * picks up, if any (true: the original's C set). An object o qualifies
 * when bit 7 of its +$32 is set and bit 0 clear, bit 7 of +$49 is set,
 * +$5E is zero, it overlaps self in depth ($0053EA) and, with
 * d = (o.x + o.half) - (self.x - self.half) (words at +$02, +$66),
 * d is not negative and d - 2 * (self.half + o.half) is (the original's
 * BMI and BPL on 16 bits). A kind +$0C of $8C-$94 is used up: 1000 or
 * 5000 points ($001BB8) and sound $0429, a life (+$82 + 1, $001CC4,
 * sound $0428), health + $20 or full ($68; sound $0427); then o's +$00,
 * +$49 and +$1E are cleared. Any other kind is a weapon: when self was
 * already carrying one (bit 0 of +$32, now set), the old one (+$34)
 * drops where o is (its +$32 bit 0 cleared, position +$20 and +$24 from
 * o, +$5E and +$5A cleared, animation $16; one use +$72 off: state 8,
 * or when none is left state $0A, +$49 bit 7 cleared and +$72 = $3C);
 * then o is carried: its +$32 bit 0 set and bit 1 cleared, +$34 = self
 * and self's +$34 = o, state 2, and self's +$38 = o's kind. Its caller
 * $00BD06 reads C alone.
 */
bool sor2_pick_up(uint32_t self) {
    uint32_t item = ITEM_FIRST;
    for (unsigned i = 0; i < ITEM_COUNT; i++, item += ITEM_SIZE) {
        const uint8_t f32 = sor2_r8(item + OBJ_FLAGS_32);
        if ((f32 & 0x80u) == 0u || (f32 & 0x01u) != 0u || (sor2_r8(item + OBJ_FLAGS_49) & 0x80u) == 0u ||
            sor2_r16(item + OBJ_HEIGHT) != 0u || !sor2_depth_overlap(self, item)) {
            continue;
        }
        const uint16_t o_half = sor2_r16(item + OBJ_HALF_WIDTH);
        const uint16_t s_half = sor2_r16(self + OBJ_HALF_WIDTH);
        const uint16_t d = (uint16_t)((uint16_t)(sor2_r16(item + OBJ_X) + o_half) -
                                      (uint16_t)(sor2_r16(self + OBJ_X) - s_half));
        if ((d & 0x8000u) != 0u) continue;
        const uint16_t limit = (uint16_t)((uint16_t)(s_half + s_half) + o_half + o_half);
        if (((uint16_t)(d - limit) & 0x8000u) == 0u) continue;
        const uint16_t kind = sor2_r16(item + OBJ_KIND);
        if (kind >= 0x8Cu && kind <= 0x94u) {
            take_item(self, kind);
            sor2_w16(item + OBJ_STATE, 0u);
            sor2_w8(item + OBJ_FLAGS_49, 0u);
            sor2_w8(item + OBJ_1E, 0u);
            return true;
        }
        const uint8_t carrying = sor2_r8(self + OBJ_FLAGS_32);
        sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(carrying | 0x01u));
        if ((carrying & 0x01u) != 0u) {
            const uint32_t old = sor2_r32(self + OBJ_LINKED);
            clear_bit8(old + OBJ_FLAGS_32, 0x01u);
            sor2_w32(old + OBJ_POS_X, sor2_r32(item + OBJ_POS_X));
            sor2_w32(old + OBJ_POS_Y, sor2_r32(item + OBJ_POS_Y));
            sor2_w32(old + OBJ_HEIGHT, 0u);
            sor2_w32(old + OBJ_SPEED_5A, 0u);
            sor2_w16(old + OBJ_ANIM, 0x16u);
            const uint16_t uses = (uint16_t)(sor2_r16(old + OBJ_72) - 1u);
            sor2_w16(old + OBJ_72, uses);
            if ((uses & 0x8000u) == 0u) {
                sor2_w16(old + OBJ_STATE, 8u);
            } else {
                sor2_w16(old + OBJ_STATE, 0x0Au);
                clear_bit8(old + OBJ_FLAGS_49, 0x80u);
                sor2_w16(old + OBJ_72, 0x3Cu);
            }
        }
        set_bit8(item + OBJ_FLAGS_32, 0x01u);
        sor2_w16(self + OBJ_WEAPON, sor2_r16(item + OBJ_KIND));
        sor2_w32(item + OBJ_LINKED, self);
        sor2_w32(self + OBJ_LINKED, item);
        sor2_w16(item + OBJ_STATE, 2u);
        clear_bit8(item + OBJ_FLAGS_32, 0x02u);
        return true;
    }
    return false;
}
