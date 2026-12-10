/*
 * SoR2 native game logic: a player's frame, run through its state's
 * handler.
 */
#include "sor2_game.h"

#define STATE_TABLES 0x00B4C4u /* by kind: a word offset to its 30 state slots */
#define OBJ_STATE 0x00u
#define OBJ_KIND 0x0Cu
#define OBJ_TIMER 0x50u
#define OBJ_LIVES 0x82u

/*
 * The handler of `self`'s state (+$00 & $FE; 0 runs nothing) for its kind
 * (+$0C & $FE): the word-offset tables at $B4C4 (kinds 0-6: $ACC0, $ACFC,
 * $AD38, $AD74), slot state / 2 - 1. Each handler is given what it reads
 * of the dispatcher's registers: A1 `other`, D7 `buttons`, D3.B `d3`.
 * A handler that no Stage 1 route runs stops at sor2_outside_slice.
 */
static uint32_t run_state(uint32_t self, uint32_t other, uint16_t buttons, uint8_t d3, uint32_t a6, uint16_t *d6,
                          uint16_t *d7) {
    *d7 = buttons;
    const uint16_t state = (uint16_t)(sor2_r16(self + OBJ_STATE) & 0xFEu);
    if (state == 0u) return a6;
    uint32_t table = STATE_TABLES + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r16(self + OBJ_KIND) & 0xFEu);
    table += (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(table, 2u));
    const uint32_t slot = table + state - 2u;
    const uint32_t handler = slot + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(slot, 2u));
    switch (handler) {
    case 0x00AE96u: sor2_special_axel(self, d3); break;
    case 0x00AEF4u: sor2_moving_attack_state(self, d3); break;
    case 0x00AF6Eu: sor2_forward_special_axel(self, d3); break;
    case 0x00AFF8u: sor2_special_blaze(self, d3); break;
    case 0x00B0AAu: sor2_leap_attack_state(self, d3); break;
    case 0x00B18Au: sor2_special_max(self, d3); break;
    case 0x00B558u: sor2_player_wait_start(self, other, buttons); break;
    case 0x00B5E0u: a6 = sor2_player_select(self, other, buttons, a6); break;
    case 0x00B522u: sor2_player_out(self); break;
    case 0x00B742u: sor2_player_continue(self, other, buttons); break;
    case 0x00B83Eu: sor2_player_initials(self, buttons); break;
    case 0x00BB62u: sor2_player_down_out(self); break;
    case 0x00BBA0u: sor2_player_knocked_out(self); break;
    case 0x00BC80u: sor2_player_timer_out(self); break;
    case 0x00BD06u: sor2_player_walk(self, buttons); break;
    case 0x00C0F2u: sor2_jump_state(self, d3, buttons, d6); break;
    case 0x00C25Eu: sor2_hit_reel_state(self, buttons); break;
    case 0x00C2B6u: sor2_player_knocked_down(self, buttons); break;
    case 0x00C468u: sor2_combo_attack_state(self, d3); break;
    case 0x00C58Eu: sor2_knee_state(self, d3); break;
    case 0x00C5E6u: sor2_hold_blow_state(self, d3); break;
    case 0x00C61Eu: sor2_wait_to_enter(self); break;
    case 0x00C77Cu: sor2_held_facing_state(self, d6, d7); break;
    case 0x00C86Cu: sor2_held_behind_state(self, d6, d7); break;
    case 0x00C900u: sor2_leap_kind4(self); break;
    case 0x00C9B4u: sor2_leap_kind2(self); break;
    case 0x00CA26u: sor2_hold_front_state(self, buttons); break;
    case 0x00CC48u: sor2_hold_behind_state(self, buttons, d6); break;
    case 0x00CF68u: sor2_hold_turn_state(self, buttons); break;
    case 0x00D132u: sor2_follow_throw_by_anim(self); break;
    case 0x00D356u: sor2_follow_throw(self); break;
    case 0x00B1E2u: sor2_slide_attack_state(self, d3); break;
    case 0x00CDB2u: sor2_hold_jump_state(self, buttons, d3); break;
    case 0x00B30Cu: sor2_player_air_attack(self, d3); break;
    case 0x00C656u: sor2_player_weapon_throw(self); break;
    case 0x00C750u: sor2_player_hold_hit_state(self, d3); break;
    case 0x00C97Cu: sor2_player_land_score_state(self); break;
    case 0x00B2B4u: sor2_special_skate(self, d3); break;
    case 0x00B148u: sor2_forward_special_blaze(self, d3); break;
    case 0x00B256u: sor2_forward_special_max(self, d3); break;
    case 0x00B3A6u: sor2_forward_special_skate(self, d3, buttons); break;
    /* Not lifted: any other address. */
    default: sor2_outside_slice(handler); break;
    }
    return a6;
}

/*
 * @routine $00B4CC
 *
 * A player's frame: `self` (A2), the other player `other` (A1), its
 * buttons `buttons` (D7.W; its Stage 1 callers $007676 and $00768A load
 * FC6E for $FFEF00 and FC70 for $FFF000) and the caller's D3.B `d3`,
 * which the attack handlers pass on. With FCC9 set the buttons are
 * ignored. With lives left (+$82 not negative) and start (bit 7), FC3F is
 * set and sound 0 requested (pause). The timer +$50 counts down to 0.
 * Then the state's handler, the score ($001B3C), and the move ($00D6C8,
 * the original's tail). `in` holds the caller's D3.B (`d3`, which the
 * attack handlers pass on), A6 and the rest. It returns the D6.W and
 * D7.W the move leaves, which the stage frame's area flow reads, the
 * move's D3.B (SF/ST and the y move's $0053EA) and `in`'s A6. Of the
 * handlers only $00B5E0 (choosing a
 * character) changes A6 on the routes; its A6 is passed on.
 * Its callers read no other register or flag it leaves.
 */
sor2_left_t sor2_player_tick(uint32_t self, uint32_t other, uint16_t buttons, sor2_left_t in) {
    const uint8_t d3 = in.d3;
    if (sor2_r8(0xFFFFFCC9u) != 0u) buttons = 0u;
    if ((sor2_r16(self + OBJ_LIVES) & 0x8000u) == 0u && (buttons & 0x80u) != 0u) {
        sor2_w8(0xFFFFFC3Fu, 0xFFu);
        sor2_sound_request(0u);
    }
    const uint16_t timer = sor2_r16(self + OBJ_TIMER);
    if (timer != 0u) sor2_w16(self + OBJ_TIMER, (uint16_t)(timer - 1u));
    uint16_t d6 = in.d6, d7; /* the move sets D6 and D7 */
    in.a6 = run_state(self, other, buttons, d3, in.a6, &d6, &d7);
    sor2_draw_score(self);
    return sor2_player_move_bounded(self, in);
}

/*
 * @routine $00B44E
 *
 * A player's frame while it moves freely (entering the stage): `self`
 * (A2), the other player `other` (A1), its buttons `buttons` (D7.W) and
 * the caller's D3.B `d3`, as for $00B4CC. With FCC9 set the buttons are
 * ignored. The timer +$50 is held at $78; then the state's handler and
 * the score ($001B3C); then the player moves by its speed (+$40 x,
 * +$44 y; 16.16) with no bounds or touch check, the screen copies
 * (+$02 = x + +$5A, +$06 = y + +$5E) follow and the speed is cleared.
 * It returns the D6.W its state handler leaves (`d6` when none sets it)
 * and, in `d7`, the D7.W (the buttons; the held states mask them): the
 * walk-off $00845C and the line-up $008550 pass them to $008812. Its
 * callers read no other register or flag it leaves.
 */
uint16_t sor2_player_tick_free_d6(uint32_t self, uint32_t other, uint16_t buttons, uint8_t d3, uint16_t d6,
                                  uint16_t *d7) {
    if (sor2_r8(0xFFFFFCC9u) != 0u) buttons = 0u;
    sor2_w16(self + OBJ_TIMER, 0x78u);
    (void)run_state(self, other, buttons, d3, 0u, &d6, d7);
    sor2_draw_score(self);
    const uint32_t x = sor2_r32(self + 0x20u) + sor2_r32(self + 0x40u);
    sor2_w32(self + 0x20u, x);
    sor2_w32(self + 0x02u, x + sor2_r32(self + 0x5Au));
    sor2_w32(self + 0x40u, 0u);
    const uint32_t y = sor2_r32(self + 0x24u) + sor2_r32(self + 0x44u);
    sor2_w32(self + 0x24u, y);
    sor2_w32(self + 0x06u, y + sor2_r32(self + 0x5Eu));
    sor2_w32(self + 0x44u, 0u);
    return d6;
}

void sor2_player_tick_free(uint32_t self, uint32_t other, uint16_t buttons, uint8_t d3) {
    uint16_t d7;
    (void)sor2_player_tick_free_d6(self, other, buttons, d3, 0u, &d7);
}
