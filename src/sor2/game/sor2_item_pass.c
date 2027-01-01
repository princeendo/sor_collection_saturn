/*
 * The item pass (M2.2b): the six objects at $FFF700 that hold items,
 * weapons and other stage objects, each run through its state's handler.
 */
#include "sor2_game.h"

enum {
    ITEM_FIRST = 0xFFFFF700u, /* six objects of $80 bytes */
    ITEM_STRIDE = 0x80u,
    ITEM_COUNT = 6u,
    OBJ_STATE = 0x00u,
    OBJ_KIND = 0x0Cu,
    HIGH_TABLES = 0x010ADAu, /* + kind * 2, for kind * 2 of $78 or more: a long, the state table */
    LOW_TABLES = 0x00DDF0u,  /* + kind * 2 below $78: the enemies' state tables (as $00DD76) */
};

/*
 * The handler for `self`'s state (+$00 & $0FFE; 0 runs nothing) and kind
 * (+$0C & $FFFE): with k = kind * 2 (a word), the state table is the long
 * at $DDF0 + k for k below $78 (the enemy kinds' tables), else at $010ADA
 * + k (signed): kinds $3C-$94 name $01099A (kinds $8C-$94), $0109BA,
 * $0109DA, $0109FA (kind $46), $010A1A (kind $4A), $010A1E and $010A36
 * (kind $4E). The handler is that table's long at state * 2 - 4.
 */
static void run_state(uint32_t self, uint8_t d3) {
    const uint16_t state = (uint16_t)(sor2_r16(self + OBJ_STATE) & 0x0FFEu);
    if (state == 0u) return;
    const uint16_t k = (uint16_t)((sor2_r16(self + OBJ_KIND) & 0xFFFEu) * 2u);
    const uint32_t at = k < 0x78u ? (uint32_t)LOW_TABLES + k : HIGH_TABLES + (uint32_t)(int32_t)(int16_t)k;
    const uint32_t table = sor2_be32(sor2_data(at, 4u));
    const uint32_t slot = table + (uint32_t)(int32_t)(int16_t)(uint16_t)(state * 2u) - 4u;
    const uint32_t handler = sor2_be32(sor2_data(slot, 4u));
    switch (handler) {
    case 0x010C06u: sor2_item_idle(self); break;
    case 0x010C08u: sor2_item_scroll_off(self); break;
    case 0x010C28u: sor2_item_on_ground(self); break;
    case 0x010D0Cu: sor2_item_knocked_off(self); break;
    case 0x010DB8u: sor2_drop_to_shadow(self); break;
    case 0x010DFEu: sor2_item_fade_away(self); break;
    case 0x010E2Eu: sor2_item_fall(self); break;
    case 0x010E7Eu: sor2_item_thrown_flat(self); break;
    case 0x011BECu: sor2_item_pieces(self); break;
    case 0x011D86u: sor2_item_drop_out(self); break;
    case 0x013DAAu: sor2_enemy_approach(self, d3); break;
    case 0x015FA6u: sor2_spark_fly(self); break;
    case 0x015FEEu: sor2_spark_bounce(self); break;
    case 0x01BC86u: sor2_kind16_land_offset(self); break;
    /* Not run in Stage 1 (ticks 1623-15489 of the route, with and
     * without held life): $011C62 $011C7A $011CA6 $011CF8, the other enemy kinds'
     * handlers, and any other address. Kind $46's states (table $0109FA): */
    case 0x011C62u: sor2_kind46_fuse_light_state(self); break; /* state $10 */
    case 0x011C7Au: sor2_kind46_fuse_count_state(self); break; /* states 2, 8, $0A */
    case 0x011CA6u: sor2_kind46_fuse_fall_state(self); break;  /* state 4 */
    case 0x01BBD0u: sor2_kind22_thrown(self); break;
    case 0x011CF8u: sor2_item_bounce_fuse(self); break;
    case 0x01722Au: sor2_kind24_chain_head_state(self); break;
    case 0x01BCB6u: sor2_kind16_blink_out(self); break;     /* kinds $16, $34, $36 state $28 */
    case 0x01E050u: sor2_kind2c_flung_state(self); break;   /* kind $2C state $20 */
    case 0x01EE8Cu: sor2_kind48_dropped_state(self); break; /* kind $30 state $20 (Japan) */
    case 0x01F0BEu: sor2_kind30_debris_state(); break;      /* kind $30 state $2A */
    case 0x01F340u: sor2_kind30_thrown_state(self); break;  /* kind $30 state $2C */
    default: sor2_outside_slice(handler); break;
    }
}

/*
 * @routine $010AF0
 *
 * One frame of the six objects at $FFF700: each runs its state's handler,
 * then moves by its speed ($010F0C). Its callers ($00769A, $0087DA and
 * the other stage loops) read no register it leaves.
 */
void sor2_item_pass(uint8_t d3) {
    uint32_t obj = ITEM_FIRST;
    for (unsigned i = 0; i < ITEM_COUNT; i++, obj += ITEM_STRIDE) {
        run_state(obj, d3);
        (void)sor2_move_by_speed(obj);
    }
}
