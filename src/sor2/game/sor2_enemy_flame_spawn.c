/*
 * An enemy's thrown effect (M2.2c): the next free slot of the effect
 * chain at $FFFA00 ($20 bytes each, a parallel table at $FFA900) gets a
 * shot that starts at the enemy and flies its way.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    OBJ_FACING = 0x0Fu,    /* bit 0 */
    OBJ_X = 0x20u,         /* long: X (16.16) */
    OBJ_Y = 0x24u,         /* long */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_WAIT = 0xD4u,      /* word: frames to the next shot */
    SLOTS = 0xFFFFFA00u,   /* effect slots, $20 bytes */
    SLOT_SPEEDS = 0xFFFFAF00u, /* added to a slot: its speeds (two longs) */
    SLOT_X = 0x02u,        /* long */
    SLOT_Y = 0x06u,        /* long */
    SLOT_ANIM = 0x0Eu,     /* word */
    SLOT_10 = 0x10u,       /* word */
    SLOT_FLAGS = 0x1Eu,    /* byte; bit 4: in use */
    SLOT_NEXT = 0x1Fu,     /* byte: the next slot's index (0: none) */
    SOUND_SHOT = 0x043Cu,
};

/*
 * @routine $017190
 *
 * The shot of the enemy `self` (A2) from the effect chain at `slot` (A0;
 * its caller $017164 passes self's +$AA). While +$D4 is set it counts
 * down. At 0 it becomes 6 and the chain is walked: the slot whose +$1F
 * index n (a signed byte, 0 ends the walk with nothing) gives $FFFA00 +
 * n * $20, until one is free (+$1E bit 4 clear). That slot gets +$10 =
 * $FFFF, +$1E = $1C, speeds at slot - $5100: X = self's X speed + $20000
 * (or - $20000 when that is negative), Y = self's Y speed; position
 * self's X and Y (16.16) + ($FFF00000, negated facing right; $FFC00000),
 * animation $1A, and sound $043C. Its caller reads no register it leaves.
 */
void sor2_enemy_shot(uint32_t self, uint32_t slot) {
    const uint16_t wait = sor2_r16(self + OBJ_WAIT);
    if (wait != 0u) {
        sor2_w16(self + OBJ_WAIT, (uint16_t)(wait - 1u));
        return;
    }
    sor2_w16(self + OBJ_WAIT, 6u);
    do {
        const uint8_t n = sor2_r8(slot + SLOT_NEXT);
        if (n == 0u) return;
        const uint16_t off = (uint16_t)((uint16_t)(int16_t)(int8_t)n << 5);
        slot = SLOTS + (uint32_t)(int32_t)(int16_t)off;
    } while ((sor2_r8(slot + SLOT_FLAGS) & 0x10u) != 0u);
    const uint32_t speeds = slot + SLOT_SPEEDS;
    uint32_t sx = sor2_r32(self + OBJ_SPEED_X);
    sx += (int32_t)sx < 0 ? 0u - 0x00020000u : 0x00020000u;
    const uint32_t sy = sor2_r32(self + OBJ_SPEED_Y);
    uint32_t dx = 0xFFF00000u;
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) dx = 0u - dx;
    sor2_w16(slot + SLOT_10, 0xFFFFu);
    sor2_w8(slot + SLOT_FLAGS, 0x1Cu);
    sor2_w32(speeds, sx);
    sor2_w32(speeds + 4u, sy);
    sor2_w32(slot + SLOT_X, sor2_r32(self + OBJ_X) + dx);
    sor2_w32(slot + SLOT_Y, sor2_r32(self + OBJ_Y) + 0xFFC00000u);
    sor2_w16(slot + SLOT_ANIM, 0x1Au);
    sor2_sound_request(SOUND_SHOT);
}
