/*
 * Enemy kind $30 (table $01E674; M2.2c, Stage 8): state $14, its start.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_SCREEN_Y = 0x06u,   /* long */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_FLAGS_49 = 0x49u,   /* byte; bit 7: can be hit */
    OBJ_HEIGHT = 0x5Eu,     /* long */
    OBJ_ANIM_BASE = 0xC4u,  /* word: added to its animations */
    OBJ_MOVE = 0xCEu,       /* word */
    OBJ_FLAGS_DE = 0xDEu,   /* byte; bit 2: set up, bit 3 */
    OBJ_LEVEL = 0xDFu,      /* byte: the difficulty level */
    OBJ_PARAMS = 0xE0u,     /* 32 bytes: the level's parameters */
    IO_VERSION = 0xA10001u, /* bit 7: an export console */
    PALETTE = 0x01E842u,    /* $001808 records */
    LEVELS = 0x01E782u,     /* 32 bytes a level, 0 to 5 */
    LEVEL_MAX = 5u,
    EXPORT_ANIM_BASE = 0x20u,
    ALL_EFFECTS = 0x0Du,    /* the thirteen effect slots at $FFFA60 */
    DROP_HEIGHT = 0x01100000u,
    STATE_WAIT = 0x18u,
};

/*
 * @routine $01E6CC
 *
 * Kind $30's state $14. The first time (+$DE bit 2 clear) its palette
 * ($001808, $01E842), the 32 bytes of its level (+$DF, at most 5) at
 * $01E782 + level * 32 as +$E0 to +$FF, the animation base +$C4 0 ($20
 * on an export console: bit 7 of the version register $A10001), +$CE
 * cleared, +$DE bits 3 and 2 set, +$49 bit 7 cleared and animation $32 +
 * +$C4. Then, with all thirteen effect slots free ($00E390) and an item
 * object ($010F6C), it sets up with it and the slots ($01E864), goes to
 * state $18 with +$5E = $01100000 (added to +$06 too) and runs state
 * $18's code ($01EBC0). The dispatcher reads no register it leaves.
 */
void sor2_kind30_appear_state(uint32_t self) {
    const uint8_t de = sor2_r8(self + OBJ_FLAGS_DE);
    if ((de & 0x04u) == 0u) {
        sor2_load_palette(PALETTE);
        const uint8_t level = sor2_r8(self + OBJ_LEVEL) > LEVEL_MAX ? LEVEL_MAX : sor2_r8(self + OBJ_LEVEL);
        const uint8_t *src = sor2_data(LEVELS + (uint32_t)level * 32u, 32u);
        for (unsigned i = 0; i < 32u; i++) sor2_w8(self + OBJ_PARAMS + i, src[i]);
        sor2_w16(self + OBJ_ANIM_BASE, 0u);
        if ((sor2_dev_read(IO_VERSION, 1u) & 0x80u) != 0u) sor2_w16(self + OBJ_ANIM_BASE, EXPORT_ANIM_BASE);
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x08u));
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x04u));
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | 0x32u));
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + sor2_r16(self + OBJ_ANIM_BASE)));
    }
    if (sor2_count_free_effects() < ALL_EFFECTS) return;
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) return;
    sor2_kind30_setup(self, s.obj);
    sor2_w16(self + OBJ_STATE, STATE_WAIT);
    sor2_w32(self + OBJ_HEIGHT, DROP_HEIGHT);
    sor2_w32(self + OBJ_SCREEN_Y, sor2_r32(self + OBJ_SCREEN_Y) + DROP_HEIGHT);
    sor2_kind30_wait_last_pair(self);
}
