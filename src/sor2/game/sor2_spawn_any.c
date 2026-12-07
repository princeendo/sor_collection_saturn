/*
 * Taking any free enemy object, whoever is in play (M2.2c, Stage 2 on):
 * the bosses' and later stages' spawners ($018C82, $01B22C, $01CA04 and
 * others).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    ENEMY_FIRST = 0xFFFFF600u, /* enemy objects, taken from here down by $100 */
    ENEMY_STRIDE = 0x100u,
    ENEMY_COUNT = 6u,
    OBJ_STATE = 0x00u, /* word: 0 is a free slot */
    OBJ_LINK = 0x10u,  /* word: $FFFF for none */
};

/*
 * @routine $00E3B4
 *
 * Take the first free enemy object (state word 0) of $FFF600 down to
 * $FFF100 by $100, and reset it as $00E3DC does: link +$10 = $FFFF, the
 * longs +$40, +$44, +$5A, +$5E and the bytes +$1E, +$49, +$48, +$32,
 * +$1F, +$9B cleared. Returns it (A0, C clear); with none free, not found
 * with A0 = $FFF000. It restores D2. Its callers ($018C82, $01CA04 and
 * others) read C and A0.
 */
sor2_slot_t sor2_take_any_enemy_slot(void) {
    uint32_t obj = ENEMY_FIRST;
    for (unsigned i = 0; i < ENEMY_COUNT; i++, obj -= ENEMY_STRIDE) {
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
            sor2_w8(obj + 0x9Bu, 0u);
            return (sor2_slot_t){true, obj};
        }
    }
    return (sor2_slot_t){false, obj};
}
