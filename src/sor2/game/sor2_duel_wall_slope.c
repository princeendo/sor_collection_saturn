/*
 * The duel's sloped walls on stage $0C (M2.2c-coverage): $0101FA
 * (sor2_duel_walls, sor2_duel_round.c) runs this check for both players
 * and the six item objects each frame on that stage only.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_X = 0x20u,        /* word */
    OBJ_Y = 0x24u,        /* word: the depth */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_FLAGS = 0x49u,    /* byte: bits 4 and 5, no wall check */
    OBJ_HELD = 0x5Eu,     /* word: nonzero, no wall check */
    NEAR_TABLE = 0x010292u, /* one wall, read down from here (Y below $C0) */
    NEAR_BASE = 0x00A0u,
    FAR_TABLE = 0x0102A2u,  /* two walls, read down from here (Y $C0 and up) */
    FAR_BASE = 0x00C0u,
    WALL_SPLIT = 0x00C0u,
};

/*
 * @routine $01022A
 *
 * One object's (`obj`, A5) sloped walls: none when +$49 has bit 4 or 5
 * set or +$5E is nonzero. Else from the depth +$24 one wall (Y below
 * $C0: Y - $A0, the table that ends at $010292) or two (Y - $C0, the
 * table that ends at $0102A2), each read downwards as a long speed and
 * two edges (words). Each edge less twice the depth's offset (16 bits)
 * is compared with X +$20 (signed): X at or right of the first edge
 * ends the check; else X at or right of the second sets the X speed
 * +$40 to the wall's long and ends it; else the next wall. Its callers
 * ($010208, $010210, $01021C in $0101FA) read no register it leaves.
 */
void sor2_duel_wall_push(uint32_t obj) {
    if ((sor2_r8(obj + OBJ_FLAGS) & 0x10u) != 0u) return;
    if ((sor2_r8(obj + OBJ_FLAGS) & 0x20u) != 0u) return;
    if (sor2_r16(obj + OBJ_HELD) != 0u) return;
    uint16_t depth = sor2_r16(obj + OBJ_Y);
    uint32_t at;
    unsigned walls;
    if (depth < WALL_SPLIT) {
        at = NEAR_TABLE;
        depth = (uint16_t)(depth - NEAR_BASE);
        walls = 1u;
    } else {
        at = FAR_TABLE;
        depth = (uint16_t)(depth - FAR_BASE);
        walls = 2u;
    }
    const uint16_t shift = (uint16_t)(0u - (uint16_t)(depth + depth));
    const int16_t x = (int16_t)sor2_r16(obj + OBJ_X);
    for (unsigned i = 0; i < walls; i++) {
        at -= 8u;
        const uint8_t *wall = sor2_data(at, 8u);
        const uint32_t speed = sor2_be32(wall + 4u);
        if ((int16_t)(uint16_t)(shift + sor2_be16(wall + 2u)) <= x) return;
        if ((int16_t)(uint16_t)(shift + sor2_be16(wall)) <= x) {
            sor2_w32(obj + OBJ_SPEED_X, speed);
            return;
        }
    }
}
