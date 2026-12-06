/*
 * Taking a free item object (M2.2b): the six objects at $FFF700 that
 * hold items, weapons and other stage objects.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    ITEM_FIRST = 0xFFFFF700u, /* six item objects of $80 bytes */
    ITEM_STRIDE = 0x80u,
    ITEM_COUNT = 6u,
    OBJ_STATE = 0x00u, /* word: 0 is a free object */
    OBJ_LINK = 0x10u,  /* word: $FFFF for none */
};

/*
 * @inside $010FBE, the shared ending of $010F6C (reached by falling
 * through; the two table calls at $00B47A and $00B516 that name it are
 * not on the route): found, with C clear.
 */
static sor2_slot_t found(uint32_t obj) { return (sor2_slot_t){true, obj}; }

/*
 * @routine $010F6C
 *
 * Take the first free item object (state word 0) of the six at $FFF700:
 * its link +$10 becomes $FFFF, the longs +$40, +$44, +$5A, +$5E and the
 * bytes +$1E, +$49, +$48, +$32, +$1F 0, and +$72 3. Returns it (A0, C
 * clear); with none free, not found (C set) and A0 past the last
 * ($FFFA00). It restores D2. Callers ($00E250 and the stage objects'
 * spawners) read C and A0.
 */
sor2_slot_t sor2_take_item_slot(void) {
    uint32_t obj = ITEM_FIRST;
    for (unsigned i = 0; i < ITEM_COUNT; i++, obj += ITEM_STRIDE) {
        if (sor2_r16(obj + OBJ_STATE) == 0u) {
            sor2_w16(obj + OBJ_LINK, 0xFFFFu);
            sor2_w32(obj + 0x40u, 0u);
            sor2_w32(obj + 0x44u, 0u);
            sor2_w32(obj + 0x5Au, 0u);
            sor2_w32(obj + 0x5Eu, 0u);
            sor2_w8(obj + 0x1Eu, 0u);
            sor2_w8(obj + 0x49u, 0u);
            sor2_w8(obj + 0x48u, 0u);
            sor2_w8(obj + 0x32u, 0u);
            sor2_w8(obj + 0x1Fu, 0u);
            sor2_w16(obj + 0x72u, 3u);
            return found(obj);
        }
    }
    return (sor2_slot_t){false, obj};
}
