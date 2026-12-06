/*
 * The floor that pushes objects in sections 0-2 of stage $0C (M2.2b): an
 * object on the ground in some X and Y bands is given an X speed.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    STAGE = 0xFFFFFC42u,    /* word */
    SECTION = 0xFFFFFC44u,  /* word */
    PUSH_STAGE = 0x0Cu,
    PUSH_LAST_SECTION = 0x04u,
    LARGE_FIRST = 0xFFFFEF00u,
    LARGE_SIZE = 0x100u,
    LARGE_COUNT = 8u,
    ITEM_FIRST = 0xFFFFF700u,
    ITEM_SIZE = 0x80u,
    ITEM_COUNT = 6u,
    OBJ_SHADOW_X = 0x20u,   /* word: X */
    OBJ_DEPTH = 0x24u,      /* word: the shadow's Y */
    OBJ_PUSH = 0x40u,       /* long: an X speed added to the object's move */
    OBJ_FLAGS_49 = 0x49u,   /* bits 4, 5: held, holding */
    OBJ_HEIGHT = 0x5Eu,     /* word: height above the ground */
    NEAR_BANDS = 0x0077B4u, /* five entries below it, read downwards */
    FAR_BANDS = 0x0077D4u,  /* four entries below it, read downwards */
};

/*
 * @inside $00772C (outside the Stage 1 slice: only $0076EE calls it, on
 * stage $0C; checked through $0076EE's sweeps)
 *
 * Push the object `obj` (A5) when it is on the ground (+$5E zero) and not
 * held or holding (+$49 bits 4, 5): for its depth y = +$24, the table
 * below $0077B4 (y below $C0, five entries, y - $A0) or below $0077D4
 * (four, y - $C0), read downwards; with e = -2 * (y - base), each entry
 * (a long speed, then two words) ends the search when e + the first word
 * is at most +$20 (signed), else sets +$40 to the speed when e + the
 * second word is.
 */
static void push(uint32_t obj) {
    if ((sor2_r8(obj + OBJ_FLAGS_49) & 0x30u) != 0u || sor2_r16(obj + OBJ_HEIGHT) != 0u) return;
    uint16_t y = sor2_r16(obj + OBJ_DEPTH);
    uint32_t at;
    unsigned n;
    if (y < 0xC0u) {
        at = NEAR_BANDS;
        y = (uint16_t)(y - 0xA0u);
        n = 5u;
    } else {
        at = FAR_BANDS;
        y = (uint16_t)(y - 0xC0u);
        n = 4u;
    }
    y = (uint16_t)(0u - (uint16_t)(y * 2u));
    for (unsigned i = 0; i < n; i++) {
        at -= 4u;
        const uint32_t speed = sor2_be32(sor2_data(at, 4u));
        at -= 2u;
        if ((int16_t)(uint16_t)(y + sor2_be16(sor2_data(at, 2u))) <= (int16_t)sor2_r16(obj + OBJ_SHADOW_X)) return;
        at -= 2u;
        if ((int16_t)(uint16_t)(y + sor2_be16(sor2_data(at, 2u))) <= (int16_t)sor2_r16(obj + OBJ_SHADOW_X)) {
            sor2_w32(obj + OBJ_PUSH, speed);
            return;
        }
    }
}

/*
 * @routine $0076EE
 *
 * On stage $0C ($FFFC42), sections 0-2 ($FFFC44 at most 4), push the
 * eight large objects at $FFEF00 and the six items at $FFF700 ($00772C).
 * Its callers ($005DE0, $007666, $007A02) read none of the registers it
 * leaves.
 */
void sor2_floor_push(void) {
    if (sor2_r16(STAGE) != PUSH_STAGE || sor2_r16(SECTION) > PUSH_LAST_SECTION) return;
    for (uint32_t k = 0; k < LARGE_COUNT; k++) push(LARGE_FIRST + k * LARGE_SIZE);
    for (uint32_t k = 0; k < ITEM_COUNT; k++) push(ITEM_FIRST + k * ITEM_SIZE);
}
