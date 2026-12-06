/*
 * Enemy kind $0C (M2.2b): the handlers that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $014426 (a long a state, slot
 * state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_SCREEN_X = 0x02u,  /* long: the screen copy of +$20 */
    OBJ_SCREEN_Y = 0x06u,  /* long: the screen copy of +$24 */
    OBJ_TAG = 0x0Au,       /* word: an item's picture */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,   /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended; bit 4 */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_HEIGHT = 0x28u,    /* word */
    OBJ_SPEED_2A = 0x2Au,  /* long: the X speed of a thrown item */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* bit 0: holds an item (+$34); 7 */
    OBJ_LINKED = 0x34u,    /* long: the linked object */
    OBJ_HELD = 0x38u,      /* word: the held item's kind */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_LAST_SPEED_Z = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7 */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_OFFSET_Y = 0x5Eu,  /* long: the height above the shadow */
    OBJ_BOX_66 = 0x66u,    /* word */
    OBJ_BOX_68 = 0x68u,    /* word */
    OBJ_BOX_6A = 0x6Au,    /* word */
    OBJ_TIMER_72 = 0x72u,  /* word */
    OBJ_LIFTING = 0xC0u,   /* byte: $FF while it lifts its item */
    OBJ_MOVE = 0xCEu,      /* word: the move kind drawn; at entry, how it starts */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    OBJ_MOVE_D2 = 0xD2u,   /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 0; bit 3 */
    OBJ_LEVEL = 0xDFu,     /* byte: which of the eight odds records */
    OBJ_ODDS = 0xE0u,      /* 32 bytes: the move odds and ranges */
    ODDS_RECORDS = 0x0144CAu, /* eight records of 32 bytes */
    PALETTE_A = 0x014620u, /* $001808 records */
    PALETTE_B = 0x014642u,
    FADE_COLOURS = 0x014AB6u, /* 16 colours for $0018D0 */
    ITEM_KIND = 0x3Cu,
    THROW_SOUND = 0x0424u,
    ITEM_TAG = 0x0220u,
    LIFT_SOUND = 0x0436u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/*
 * @routine $014A42
 *
 * State $20 of kind $0C (table $014426), coming in: animation 6, +$44
 * $8000. Every 16th frame (+$D0 counting down from $0F) one step of the
 * fade in of the 16 colours at $014AB6 into palette line 1 ($0018D0, level
 * 7 - +$D2); after the eighth step (+$D2 = 8) +$CE, +$D2, +$44, +$D0 and
 * +$C0 are cleared and it goes to state $1A with animation 8. $01446A
 * jumps here; the dispatcher reads no register it leaves.
 */
void sor2_kind12_enter_state(uint32_t self) {
    set_anim(self, 0x06u);
    sor2_w32(self + OBJ_LAST_SPEED_Z, 0x00008000u);
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, wait);
    if ((wait & 0x8000u) == 0u) return;
    sor2_w16(self + OBJ_MOVE_D0, 0x0Fu);
    const uint16_t step = sor2_r16(self + OBJ_MOVE_D2);
    if (step == 8u) {
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D2, 0u);
        sor2_w32(self + OBJ_LAST_SPEED_Z, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w8(self + OBJ_LIFTING, 0u);
        sor2_w16(self + OBJ_STATE, 0x1Au);
        set_anim(self, 0x08u);
        return;
    }
    sor2_fade_palette(FADE_COLOURS, 0x20u, (uint16_t)(7u - step), 0x0Fu);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(step + 1u));
}

/* $0144A6, $0145FC: a palette, then state 2 with animation 0. */
static void start_standing(uint32_t self, uint32_t palette) {
    sor2_load_palette(palette);
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    sor2_w16(self + OBJ_STATE, 2u);
    set_anim(self, 0x00u);
}

/*
 * @routine $01446A
 *
 * State $14 of kind $0C (table $014426), its first frame: the 32 bytes of
 * odds record min(+$DF, 7) at $0144CA go to +$E0, and +$CE (cleared) says
 * how it starts: 1 comes in at X $0B0C, Y $0168 fading in (bit 3 of +$DE
 * set, bit 7 of +$49 cleared, state $20, animation 6, then $014A42); 2
 * stands with the palette at $014642; any other with the one at $014620.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind12_start_state(uint32_t self) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > 7u) level = 7u;
    const uint8_t *odds = sor2_data(ODDS_RECORDS + (uint32_t)level * 32u, 32u);
    for (uint32_t i = 0u; i < 32u; i++) sor2_w8(self + OBJ_ODDS + i, odds[i]);
    const uint8_t how = (uint8_t)sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    if (how == 1u) {
        set8(self + OBJ_FLAGS_DE, 0x08u);
        clr8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x20u);
        set_anim(self, 0x06u);
        sor2_w32(self + OBJ_SHADOW_X, 0x0B0C0000u);
        sor2_w32(self + OBJ_SHADOW_Y, 0x01680000u);
        sor2_kind12_enter_state(self);
        return;
    }
    start_standing(self, how == 2u ? PALETTE_B : PALETTE_A);
}

/*
 * @routine $014B28
 *
 * State $1A of kind $0C (table $014426), lifting an item ($3C) over its
 * head. When its animation ends (bit 0 of +$1E) it stands: +$D0 a random
 * 4 to $21 ($00F6A0), +$CE cleared, animation 0, state 2, bit 7 of +$49
 * set, bit 0 of +$DE cleared. Before, bit 7 of +$49 is cleared and bit 0
 * of +$DE set, and by its animation frame +$18:
 *   3: the first time (+$C0 clear) it takes a free item object ($010F6C;
 *      none: nothing), linked both ways through +$34, set up as $01429E
 *      does but placed at offsets $FFE20000, $FFC10000 with animation $14
 *      and Z speed $FFFD0000, +$C0 set and sound $0436 requested; after,
 *      the item rises by its Z speed (+$4000 a frame) to height
 *      $FFC30000, where self's +$16 becomes 1 and the item's animation 0.
 *   2: the item is placed at offsets $FFE20000, $FFC30000 ($010FC8).
 *   1: both hold (bit 0 of +$32 set, +$38 $3C), the item's bit 4 of +$1E
 *      cleared.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind12_lift_state(uint32_t self) {
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x1Eu) + 4u));
        sor2_w16(self + OBJ_MOVE, 0u);
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        set8(self + OBJ_FLAGS_49, 0x80u);
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        return;
    }
    clr8(self + OBJ_FLAGS_49, 0x80u);
    set8(self + OBJ_FLAGS_DE, 0x01u);
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 3u) {
        if (sor2_r8(self + OBJ_LIFTING) != 0u) {
            const uint32_t obj = sor2_r32(self + OBJ_LINKED);
            const uint32_t vz = sor2_r32(obj + OBJ_SPEED_Z);
            sor2_w32(obj + OBJ_SPEED_Z, vz + 0x4000u);
            const uint32_t y = sor2_r32(obj + OBJ_OFFSET_Y) + vz;
            sor2_w32(obj + OBJ_OFFSET_Y, y);
            if ((int32_t)y < (int32_t)0xFFC30000u) return;
            sor2_w32(obj + OBJ_OFFSET_Y, 0xFFC30000u);
            sor2_w16(self + OBJ_ANIM_16, 1u);
            (void)sor2_anim_with_facing(obj, self, 0u);
            return;
        }
        const sor2_slot_t slot = sor2_take_item_slot();
        if (!slot.found) return;
        const uint32_t obj = slot.obj;
        sor2_w32(self + OBJ_LINKED, obj);
        sor2_w16(self + OBJ_HELD, ITEM_KIND);
        sor2_w8(self + OBJ_LIFTING, 0xFFu);
        sor2_w32(obj + OBJ_LINKED, self);
        sor2_w16(obj + OBJ_KIND, ITEM_KIND);
        sor2_w16(obj + OBJ_TAG, ITEM_TAG);
        sor2_w8(obj + OBJ_FLAGS_49, 0x80u);
        sor2_w8(obj + OBJ_VISIBLE, 0x1Cu);
        sor2_place_at_shadow(obj, self, 0xFFE20000u, 0xFFC10000u);
        (void)sor2_anim_with_facing(obj, self, 0x14u);
        sor2_w16(obj + OBJ_STATE, 2u);
        sor2_w32(obj + OBJ_SPEED_Z, 0xFFFD0000u);
        sor2_w16(obj + OBJ_BOX_66, 8u);
        sor2_w16(obj + OBJ_BOX_68, 8u);
        sor2_w16(obj + OBJ_BOX_6A, 8u);
        set8(obj + OBJ_FLAGS_32, 0x81u);
        sor2_w16(obj + OBJ_TIMER_72, 3u);
        sor2_w16(obj + OBJ_HEIGHT, 0x18u);
        sor2_sound_request(LIFT_SOUND);
    } else if (frame == 2u) {
        sor2_place_at_shadow(sor2_r32(self + OBJ_LINKED), self, 0xFFE20000u, 0xFFC30000u);
    } else if (frame == 1u) {
        const uint32_t obj = sor2_r32(self + OBJ_LINKED);
        set8(self + OBJ_FLAGS_32, 0x01u);
        sor2_w16(self + OBJ_HELD, ITEM_KIND);
        set8(obj + OBJ_FLAGS_32, 0x01u);
        clr8(obj + OBJ_VISIBLE, 0x10u);
    }
}

/* Stand: animation 0 (keeping the facing bit), state 2. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $014C98
 *
 * State $1C of kind $0C (table $014426), a dash attack, with the
 * dispatcher's D3.B `d3`. The hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more). On animation frame +$18 = 4 with +$16 =
 * 1, the X speed +$40 = $FFA80000, negated when it faces left (+$0F bit
 * 0). Then until its animation ends (bit 0 of +$1E) the attack test
 * ($004FB2); at the end it stands (animation 0, state 2). The dispatcher
 * reads no register it leaves.
 */
void sor2_kind12_dash_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_r16(self + OBJ_FRAME) == 4u && sor2_r16(self + OBJ_ANIM_16) == 1u) {
        sor2_w32(self + OBJ_SPEED_X, 0xFFA80000u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
            sor2_w32(self + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_X)));
        }
    }
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    stand(self);
}

/*
 * @routine $014CF0
 *
 * State $1E of kind $0C (table $014426), throwing the item it holds. The
 * hit and hold reactions first ($00541A, $00552C; taken: nothing more).
 * At the animation's end (bit 0 of +$1E) it stands. Before, only on frame
 * +$18 = 2 while it holds (bit 0 of +$32, cleared here): the item +$34
 * lets go (its bit 0 of +$32 cleared, bit 1 set, bit 4 of +$1E set),
 * takes self's X +$20 and Y +$24, state 6, animation $0C, X speed +$2A
 * $FFF80000 and Z speed +$2E $00000032, X -$46 and height -$3A (16.16;
 * the X offset and the speed negated, and the item's bit 0 of +$0F set,
 * when self faces left), +$5A = 0, screen copies +$02 = +$20 and +$06 =
 * +$24, and sound $0424. The dispatcher reads no register it leaves.
 */
void sor2_kind12_throw_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) != 0u) {
        stand(self);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    const uint8_t f32 = sor2_r8(self + OBJ_FLAGS_32);
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(f32 & ~0x01u));
    if ((f32 & 0x01u) == 0u) return;
    const uint32_t obj = sor2_r32(self + OBJ_LINKED);
    clr8(obj + OBJ_FLAGS_32, 0x01u);
    sor2_w32(obj + OBJ_SHADOW_X, sor2_r32(self + OBJ_SHADOW_X));
    sor2_w32(obj + OBJ_SHADOW_Y, sor2_r32(self + OBJ_SHADOW_Y));
    set8(obj + OBJ_FLAGS_32, 0x02u);
    set8(obj + OBJ_VISIBLE, 0x10u);
    sor2_w16(obj + OBJ_STATE, 6u);
    sor2_w16(obj + OBJ_ANIM, 0x0Cu);
    sor2_w32(obj + OBJ_SPEED_2A, 0xFFF80000u);
    sor2_w32(obj + OBJ_SPEED_Z, 0x00000032u);
    uint32_t dx = 0xFFBA0000u;
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
        dx = 0u - dx;
        sor2_w32(obj + OBJ_SPEED_2A, (uint32_t)(0u - sor2_r32(obj + OBJ_SPEED_2A)));
        set8(obj + OBJ_FACING, 0x01u);
    }
    sor2_w32(obj + OBJ_SHADOW_X, sor2_r32(obj + OBJ_SHADOW_X) + dx);
    sor2_w32(obj + OBJ_OFFSET_X, 0u);
    sor2_w32(obj + OBJ_OFFSET_Y, 0xFFC60000u);
    sor2_w32(obj + OBJ_SCREEN_X, sor2_r32(obj + OBJ_SHADOW_X));
    sor2_w32(obj + OBJ_SCREEN_Y, sor2_r32(obj + OBJ_SHADOW_Y));
    sor2_sound_request(THROW_SOUND);
}
