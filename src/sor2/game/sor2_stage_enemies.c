/*
 * The six enemy objects at $FFF100 (M2.2b): their reset at a stage's
 * start.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    ENEMIES = 0xFFFFF100u,
    ENEMY_SIZE = 0x100u,
    ENEMY_COUNT = 6u,
    OBJ_STATE = 0x00u,     /* word */
    OBJ_0A = 0x0Au,        /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_10 = 0x10u,        /* word */
    OBJ_1E = 0x1Eu,        /* byte */
    OBJ_LINKS = 0x1Fu,     /* byte: slots linked */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_DEPTH = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_9B = 0x9Bu,        /* byte */
    LAST_SECTION = 0xFFFFFCCEu, /* word */
    FCD0 = 0xFFFFFCD0u,         /* word */
    FCDA = 0xFFFFFCDAu,         /* word */
};

/*
 * @routine $00DD12
 *
 * Reset the six enemy objects at $FFF100: kind +$0C = 8, +$0A = $0220,
 * state, animation and the bytes +$1E, +$1F, +$48, +$49, +$9B cleared,
 * +$10 = $FFFF, the offsets +$5A, +$5E and speeds +$40, +$44 cleared;
 * then $FFFCCE = $FFFF (no section's header has run), $FFFCD0 = 0 and
 * $FFFCDA = $7F28. Its callers ($00617C, $007E36, $0105CE, $0108E4) read
 * no register it leaves.
 */
void sor2_reset_enemies(void) {
    for (uint32_t i = 0; i < ENEMY_COUNT; i++) {
        const uint32_t obj = ENEMIES + ENEMY_SIZE * i;
        sor2_w16(obj + OBJ_KIND, 8u);
        sor2_w16(obj + OBJ_0A, 0x0220u);
        sor2_w8(obj + OBJ_1E, 0u);
        sor2_w16(obj + OBJ_ANIM, 0u);
        sor2_w16(obj + OBJ_STATE, 0u);
        sor2_w16(obj + OBJ_10, 0xFFFFu);
        sor2_w8(obj + OBJ_FLAGS_48, 0u);
        sor2_w8(obj + OBJ_9B, 0u);
        sor2_w8(obj + OBJ_FLAGS_49, 0u);
        sor2_w8(obj + OBJ_LINKS, 0u);
        sor2_w32(obj + OBJ_OFFSET_X, 0u);
        sor2_w32(obj + OBJ_HEIGHT, 0u);
        sor2_w32(obj + OBJ_SPEED_X, 0u);
        sor2_w32(obj + OBJ_SPEED_DEPTH, 0u);
    }
    sor2_w16(LAST_SECTION, 0xFFFFu);
    sor2_w16(FCD0, 0u);
    sor2_w16(FCDA, 0x7F28u);
}
