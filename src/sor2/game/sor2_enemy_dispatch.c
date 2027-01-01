/*
 * The enemy pass (M2.2b): the six enemy objects at $FFF100 ($100 apart),
 * each run through its kind's state handler, then moved in the stage's
 * walkable area.
 */
#include "sor2_game.h"

enum {
    ENEMY_FIRST = 0xFFFFF100u, /* six objects of $100 bytes */
    ENEMY_STRIDE = 0x100u,
    ENEMY_COUNT = 6u,
    OBJ_STATE = 0x00u,     /* word: the state, an index into the kind's table */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_COUNT_50 = 0x50u,  /* word: counts down to 0 */
    OBJ_LIFE = 0x80u,      /* word: the health */
    OBJ_SHOWN = 0xA8u,     /* word: the health shown, stepped toward +$80 */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 4: moved this frame (no area move) */
    KIND_TABLES = 0x00DDF0u, /* + kind * 2: a long, the kind's state table */
    NO_TABLE = 0x00DE68u,  /* kinds $1C, $28, $2A, $2E: an RTS, not a table */
    ENEMY_LIMIT = 0xFFFFFCD0u, /* word */
    KNOCK_ALL = 0xFFFFFC4Du,   /* byte: knock every enemy down first */
};

/*
 * $00DDE6 (JSR (A0)): the handler at `handler` for `self`, with the D3.B
 * the 68000 has there (`d3`). Handlers that no Stage 1 route runs go to
 * sor2_outside_slice. Returns the D3.B the handler leaves: `d3` but for
 * the handlers that return theirs.
 */
static uint8_t run_handler(uint32_t self, uint32_t handler, uint8_t d3) {
    switch (handler) {
    case 0x00E63Eu: return sor2_enemy_wait_wake_d3(self, d3);
    case 0x00E692u: sor2_enemy_blink_out(self); break;
    case 0x00E7E0u: sor2_enemy_defeated(self); break;
    case 0x00E908u: sor2_enemy_hit_reel(self); break;
    case 0x00E964u: sor2_enemy_knocked_down(self); break;
    case 0x00EBB0u: sor2_enemy_held_facing(self); break;
    case 0x00EC54u: sor2_enemy_held_behind(self); break;
    case 0x00EC9Eu: sor2_enemy_follow_throw_by_anim(self); break;
    case 0x00ED46u: sor2_enemy_follow_throw(self); break;
    case 0x00F03Au: sor2_enemy_attack(self, d3); break;
    /* kinds 8 and $0A (table $013A5A) */
    case 0x013AB2u: return sor2_kind8_start_state_d3(self, d3);
    case 0x013DAAu: sor2_enemy_approach(self, d3); break;
    case 0x01409Au: return sor2_kind8_throw_state_d3(self);
    case 0x014194u: sor2_kind8_leap_state(self); break;
    case 0x0141E2u: sor2_kind8_wield_state(self, d3); break;
    case 0x0142E8u: return sor2_kind8_wait_state_d3(self, d3);
    case 0x01438Eu: return sor2_kind8_drop_wait_state_d3(self, d3);
    case 0x0143B4u: sor2_kind8_drop_state(self); break;
    case 0x0143DCu: return sor2_kind8_lurk_state_d3(self, d3);
    /* kind $0C (table $014426) */
    case 0x01446Au: sor2_kind12_start_state(self); break;
    case 0x014664u: sor2_kind12_walk_state(self); break;
    case 0x014A42u: sor2_kind12_enter_state(self); break;
    case 0x014B28u: sor2_kind12_lift_state(self); break;
    case 0x014C98u: sor2_kind12_dash_state(self, d3); break;
    case 0x014CF0u: sor2_kind12_throw_state(self); break;
    /* Barbon, kind $0E (table $014DB2) */
    case 0x014E16u: return sor2_barbon_start_d3(self, d3);
    case 0x015058u: sor2_barbon_fight(self); break;
    case 0x01543Au: sor2_barbon_idle(self); break;
    case 0x01543Cu: sor2_barbon_walk_right(self); break;
    case 0x015458u: sor2_barbon_wait(self); break;
    case 0x0154A8u: sor2_barbon_break_out(self); break;
    case 0x01562Au: sor2_barbon_dash(self, d3); break;
    case 0x015682u: sor2_barbon_hold(self); break;
    case 0x0156DCu: sor2_barbon_throw(self); break;
    case 0x01572Eu: sor2_barbon_reel(self); break;
    case 0x0157CAu: sor2_barbon_guard_slide(self); break;
    case 0x015826u: sor2_barbon_guard(self); break;
    case 0x015882u: sor2_barbon_drop(self); break;
    /* Electra, kind $10 (table $0158F8) */
    case 0x015950u: return sor2_electra_enter_d3(self, d3);
    case 0x015B04u: sor2_electra_walk(self); break;
    case 0x015E32u: sor2_electra_wait(self); break;
    case 0x015E72u: sor2_electra_whip(self); break;
    case 0x015FA6u: sor2_spark_fly(self); break;
    case 0x015FEEu: sor2_spark_bounce(self); break;
    case 0x01603Eu: sor2_electra_jump(self, d3); break;
    case 0x0160E4u: sor2_electra_shock(self, d3); break;
    /* Signal, kind $12 (table $016350) */
    case 0x01639Cu: return sor2_signal_start_d3(self, d3);
    case 0x0165B2u: sor2_kind18_walk_state(self); break;
    case 0x016958u: sor2_signal_wait(self); break;
    case 0x0169B0u: sor2_signal_air(self); break;
    case 0x0169F2u: sor2_signal_hold(self); break;
    case 0x016A4Cu: sor2_signal_throw(self); break;
    case 0x016A9Cu: sor2_signal_slide(self, d3); break;
    case 0x016B20u: return sor2_signal_lurk_d3(self, d3);
    case 0x01D206u: sor2_kind20_leap_state(self); break;
    case 0x01A798u: sor2_kind32_grab_state(self); break;
    case 0x01BDA6u: sor2_kind22_recover_state(self); break;
    case 0x018B44u: sor2_kind26_jump_attack_state(self, d3); break;
    case 0x0198BEu: sor2_kind30_slide_state(self); break;
    case 0x01D2EEu: sor2_kind20_fall_state(self); break;
    case 0x01288Au: sor2_kind36_wait_state(self); break;
    case 0x0158AAu: sor2_barbon_leap(self); break;
    case 0x01847Au: sor2_kind34_drop_state(self); break;
    case 0x02063Au: sor2_kind50_jump_attack_state(self, d3); break;
    case 0x02076Au: sor2_kind50_after_throw_state(self); break;
    case 0x01A65Eu: sor2_kind32_carry_state(self); break;
    case 0x01D52Au: sor2_kind14_release(self); break;
    case 0x01A376u: sor2_kind20_hop(self, d3); break;
    case 0x01BD34u: sor2_kind16_leap(self); break;
    case 0x01BC86u: sor2_kind16_land_offset(self); break;
    case 0x01823Eu: sor2_kind22_jump_attack(self, d3); break;
    case 0x017BF2u: sor2_kind22_hold_17bf2(self); break;
    case 0x01236Au: sor2_kind24_hold(self); break;
    case 0x014AD6u: sor2_kind12_after_pick_up(self); break;
    case 0x01DDBCu: sor2_kind2c_thrown(self); break;
    case 0x01FCBCu: sor2_kind32_hold(self); break;
    case 0x014336u: sor2_kind8_step_down_state(self); break;
    case 0x01A26Eu: sor2_kind20_airborne_state(self); break;
    case 0x01830Eu: sor2_kind22_wake_state(self); break;
    case 0x01C07Au: sor2_kind16_anim_end_state(self); break;
    case 0x0128E6u: sor2_kind24_land_state(self); break;
    case 0x01F69Au: sor2_kind32_start_state(self); break;
    case 0x01FDFCu: sor2_kind32_wait_up_state(self); break;
    case 0x0201DAu: sor2_kind32_held_state(self); break;
    case 0x01F340u: sor2_kind30_thrown_state(self); break;
    case 0x01E8BCu: sor2_kind30_walk_state(self); break;
    case 0x01F800u: sor2_kind32_walk_state(self); break;
    case 0x01930Au: sor2_kind1e_walk_state(self); break;
    case 0x018B7Cu: sor2_kind1a_swing_state(self, d3); break;
    case 0x0138C0u: sor2_kind26_wait_state(self); break;
    case 0x0139D2u: sor2_kind26_leap_state(self); break;
    case 0x018752u: sor2_kind1a_walk_state(self); break; /* kind $1A (table $0184D2) */
    /* kinds $16, $34, $36 (table $01A976) */
    case 0x01BAD4u: sor2_kind22_throw(self, d3); break;
    case 0x01BFD6u: sor2_kind22_crouch(self); break;
    case 0x01C0E6u: sor2_kind22_recover(self); break;
    case 0x020174u: sor2_kind50_slide(self); break;   /* kind $32 (table $01F626) */
    case 0x018BCEu: return sor2_kind1a_lunge_check(self);
    case 0x01A314u: sor2_kind20_step_to_goal(self); break;
    case 0x0183A4u: sor2_kind22_wait_anim(self); break;
    case 0x018116u: sor2_kind22_recover_18116(self); break;
    case 0x01812Eu: sor2_kind22_slide(self, d3); break;
    case 0x017E30u: sor2_kind22_get_up(self); break;
    case 0x0174BAu: sor2_kind18_hop(self); break;
    case 0x0197F6u: sor2_kind1e_holding(self); break;
    case 0x01BCB6u: sor2_kind16_blink_out(self); break;
    case 0x01A722u: sor2_kind20_fall(self); break;
    case 0x01FE38u: sor2_kind32_leap(self); break;
    case 0x01FCFCu: sor2_kind32_holding(self); break;
    case 0x01CB72u: sor2_kind20_release(self); break; /* kind $14 (table $01C110) */
    case 0x01A4A8u: sor2_kind32_rise(self, d3); break; /* kind $20 (table $0199C0) */
    case 0x0183D8u: sor2_kind34_fade(self); break; /* kind $22 (table $01751C) */
    case 0x017F10u: sor2_kind34_slide(self); break; /* kind $22 (table $01751C) */
    case 0x01FF3Cu: sor2_kind50_fall(self); break; /* kind $32 (table $01F626) */
    case 0x01968Eu: sor2_kind30_grab(self, d3); break; /* kind $1E (table $01907E) */
    case 0x0129B0u: sor2_kind38_swing_state(self, d3); break; /* kind $26 (table $012948) */
    case 0x0137A4u: sor2_kind38_held(self); break; /* kind $26 (table $012948) */
    case 0x0204D0u: sor2_kind50_dash(self); break; /* kind $32 (table $01F626) */
    case 0x01EC54u: sor2_kind48_land(self); break; /* kind $30 (table $01E674) */
    case 0x01DF60u: sor2_kind44_throw(self); break; /* kind $2C (table $01D58E) */
    case 0x01BA82u: sor2_kind22_turn(self); break; /* kind $16 (table $01A976) */
    case 0x01D436u: sor2_twin_wait_hit(self); break;    /* kind $14 (table $01C110) */
    case 0x01D49Au: sor2_twin_wait_last(self); break;   /* kind $14 */
    case 0x01D276u: return sor2_twin_rise(self, d3);    /* kind $14 */
    case 0x01BCE6u: sor2_kind22_leap(self); break;      /* kinds $16, $34, $36 (table $01A976) */
    case 0x01C004u: sor2_kind22_fall(self, d3); break;  /* kinds $16, $34, $36 */
    case 0x019972u: sor2_kind30_hop(self); break;       /* kind $1E (table $01907E) */
    case 0x018364u: sor2_kind34_fall(self); break;      /* kind $22 (table $01751C) */
    case 0x01D4C2u: return sor2_kind20_lurk(self, d3);
    case 0x020934u: sor2_kind58_wait(self); break;
    case 0x01BDBEu: sor2_kind22_jump_fall(self, d3); break;
    case 0x01BF84u: sor2_kind22_trail(self); break;
    case 0x017E7Cu: sor2_kind34_state04(self); break;
    case 0x0181D4u: sor2_kind34_slide_attack(self, d3); break;
    case 0x0170F4u: sor2_kind24_call(self); break;
    case 0x0172EAu: sor2_kind24_hop(self, d3); break;
    case 0x013180u: sor2_kind38_hit(self); break;
    case 0x01ED60u: return sor2_kind48_move_up_d3(self, d3);
    case 0x01A624u: sor2_kind32_lift_held(self); break;
    case 0x0138F6u: sor2_kind26_hold_end_state(self); break;
    case 0x018A54u: sor2_kind1a_hop_state(self); break; /* kind $1A (table $0184D2) */
    case 0x020442u: sor2_kind50_run_state(self); break; /* kind $32 (table $01F626) */
    case 0x01C092u: return sor2_kind16_lurk_state(self, d3); /* kinds $16, $34, $36 (table $01A976) */
    case 0x01BE08u: sor2_kind16_hop_throw_state(self); break; /* kinds $16, $34, $36 (table $01A976) */
    case 0x0183C6u: sor2_kind22_count_to_3a(self); break; /* kind $22 (table $01751C) */
    case 0x017BACu: sor2_kind22_wait_to_wake(self); break; /* kind $22 (table $01751C) */
    case 0x013826u: sor2_kind26_held_behind(self); break; /* kind $26 (table $012948) */
    case 0x01A4FAu: sor2_kind20_drop_grab(self); break; /* kind $20 (table $0199C0) */
    case 0x01F49Cu: sor2_kind30_defeated(self); break; /* kind $30 (table $01E674) */
    case 0x0202D8u: sor2_kind32_hold_then_lift(self, d3); break; /* kind $32 (table $01F626) */
    case 0x0207E6u: sor2_kind32_attack_state(self, d3); break; /* kind $32 */
    case 0x020672u: sor2_kind32_slide_leap_state(self, d3); break; /* kind $32 */
    case 0x01A0C6u: sor2_kind20_knocked_down(self); break;  /* kind $20 (table $0199C0) */
    case 0x01A420u: sor2_kind20_drop_to_floor(self); break; /* kind $20 */
    case 0x01A45Cu: sor2_kind20_landed_leap(self); break;   /* kind $20 */
    case 0x01A5CEu: sor2_kind20_hold_count(self); break;    /* kind $20 */
    case 0x0162E0u: return sor2_electra_return_d3(self);     /* Electra, kind $10 */
    case 0x0173DCu: sor2_kind18_leap_attack(self, d3); break; /* kind $18 (table $016B6A) */
    case 0x013306u: sor2_kind38_hold(self, d3); break;      /* kind $26 (table $012948) */
    case 0x01323Au: sor2_kind38_grab_state(self); break;    /* kind $26, state $24 */
    /* Not run in Stage 1 (route ticks before 15490 or the join script):
     * the other handlers of these kinds and every handler of kinds $14,
     * $16, $18, $1A, $1E, $20, $22, $24, $26, $2C, $30, $32, $34, $36,
     * $38 and $3A; any other address. */
    case 0x01A904u: sor2_kind32_wait(self); break;
    case 0x019CE8u: sor2_kind20_walk_about_state(self); break;
    case 0x019A2Cu: sor2_kind20_start_state(self); break;
    case 0x01BA28u: sor2_kind22_hold(self); break;
    case 0x017C4Au: sor2_kind34_knocked_down(self); break;
    case 0x0181A2u: sor2_kind34_crouch(self); break;
    case 0x013400u: sor2_kind38_attack(self, d3); break;
    case 0x01744Au: return sor2_kind24_lurk_d3(self);
    case 0x019924u: return sor2_kind30_lurk_d3(self, d3);
    case 0x0184C6u: sor2_kind34_attack_end(self); break;
    case 0x01804Au: sor2_kind34_leap_attack(self, d3); break;
    case 0x02051Eu: sor2_kind50_leap(self); break;
    case 0x01D0E8u: sor2_kind14_fuse_state(self, d3); break; /* kind $14 (table $01C110) */
    case 0x020A7Au: sor2_kind58_hit_state(self); break;      /* kind $3A (table $0207F2) */
    case 0x020B16u: sor2_kind58_fly_back_state(self); break;
    case 0x020B94u: sor2_kind58_knocked_state(self); break;
    case 0x02099Cu: sor2_kind58_fly_attack_state(self, d3); break; /* kind $3A (table $0207F2) */
    case 0x020822u: sor2_kind58_build_chain_state(self); break;    /* kind $3A */
    case 0x01F0BEu: sor2_kind30_debris_state(); break;             /* kind $30 (table $01E674) */
    case 0x01EEF6u: sor2_kind30_join_fight_state(self); break;     /* kind $30 */
    case 0x01F4FCu: sor2_kind30_knocked_down_state(self); break;   /* kind $30 */
    case 0x01DD7Eu: sor2_kind2c_go_off_state(self); break;
    case 0x01E3F8u: sor2_kind2c_held_front_state(self); break;
    case 0x01E476u: sor2_kind2c_held_behind_state(self); break;
    case 0x01E050u: sor2_kind2c_flung_state(self); break;
    case 0x0190D6u: return sor2_kind30_start_state_d3(self, d3);
    case 0x019866u: sor2_kind30_holding_state(self, d3); break;
    case 0x0123EEu: sor2_kind36_holding_state(self, d3); break;
    case 0x0203F4u: sor2_kind50_dash_start(self); break;
    case 0x01C2EAu: return sor2_kind14_setup_state(self, d3);      /* kind $14 (table $01C110) */
    case 0x01CA04u: sor2_kind14_pair_entrance(self); break;        /* kind $14 */
    case 0x01CB80u: sor2_kind14_walk_in(self); break;              /* kind $14 (table $01C110) */
    case 0x01CBDAu: sor2_kind14_slow_down(self); break;            /* kind $14 (table $01C110) */
    case 0x01CCEEu: sor2_kind14_cross(self, d3); break;            /* kind $14 */
    case 0x01CD88u: sor2_kind14_throw_off(self, d3); break;        /* kind $14 */
    case 0x01CFECu: sor2_kind14_hit(self); break;                  /* kind $14 */
    case 0x01CFF8u: sor2_kind14_defeated(self); break;             /* kind $14 */
    case 0x01D004u: sor2_kind14_knocked_down(self); break;         /* kind $14 */
    case 0x0125AAu: sor2_kind24_dash(self, d3); break;             /* kind $24 (table $011DB0) */
    case 0x01265Au: sor2_kind24_leap_attack(self, d3); break;      /* kind $24 */
    case 0x0135BAu: sor2_kind26_attack_end(self, d3); break;       /* kind $26 (table $012948) */
    case 0x01A77Eu: sor2_kind20_hover_wait(self); break;           /* kind $20 (table $0199C0) */
    case 0x01EBC0u: sor2_kind30_wait_last_pair(self); break;       /* kind $30 (table $01E674) */
    case 0x01F37Cu: sor2_kind30_defeated_fall(self); break;        /* kind $30 */
    case 0x016DD6u: sor2_kind18_walk_chain(self); break;           /* kind $18 (table $016B6A) */
    case 0x01D30Eu: sor2_kind14_shoot_state(self); break; /* kind $14 (table $01C110) */
    case 0x01CEE0u: sor2_kind14_drop_state(self, d3); break; /* kind $14 (table $01C110) */
    case 0x01C5CAu: sor2_kind14_walk_state(self); break; /* kind $14 (table $01C110) */
    case 0x017FC4u: sor2_kind22_air_attack_state(self); break; /* kind $22 (table $01751C) */
    case 0x017132u: sor2_kind18_fire_run_state(self); break; /* kind $18 (table $016B6A) */
    case 0x0134CCu: sor2_kind26_charge_state(self, d3); break; /* kind $26 (table $012948) */
    case 0x0127ECu: sor2_kind24_spring_state(self, d3); break; /* kind $24 (table $011DB0) */
    case 0x01EC96u: sor2_kind30_last_wait_state(self); break; /* kind $30 (table $01E674) */
    case 0x018DC2u: sor2_kind56_step_hit(self, d3); break;
    case 0x018E74u: sor2_kind56_step_attack(self, d3); break;
    case 0x018E90u: sor2_kind56_attack(self, d3); break;
    case 0x018E96u: sor2_kind56_move(self); break;
    case 0x01EF74u: sor2_kind48_throw_high(self); break;
    case 0x01EFCAu: sor2_kind48_throw_mid(self); break;
    case 0x01F03Cu: sor2_kind48_throw_low(self); break;
    case 0x01CF2Eu: sor2_twin_stride(self, d3); break;
    case 0x01851Eu: return sor2_kind1a_setup_state(self, d3);
    case 0x018040u: sor2_kind34_air_state(self); break;
    case 0x012C00u: sor2_kind38_walk_state(self); break;
    case 0x01342Au: sor2_kind38_attack_chain(self, d3); break;
    case 0x0124A2u: sor2_kind36_attack_chain(self, d3); break;
    case 0x013954u: sor2_kind38_turn_back(self); break;
    case 0x01E08Au: sor2_kind44_spread_state(self); break;
    case 0x01783Cu: sor2_kind34_walk_about_state(self); break;
    case 0x01759Cu: sor2_kind34_start_state(self); break;
    case 0x016BBEu: return sor2_kind24_start_state_d3(self, d3);
    case 0x01D812u: sor2_kind2c_walk_state(self); break; /* kind $2C (table $01D58E) */
    case 0x01D5DEu: sor2_kind2c_start_state(self); break; /* kind $2C */
    case 0x01E230u: sor2_kind2c_chain_swing_state(self); break; /* kind $2C */
    case 0x01E576u: sor2_kind2c_lurk_state(self); break; /* kind $2C */
    case 0x01E59Cu: sor2_kind2c_drop_in_state(self); break; /* kind $2C */
    case 0x01E100u: sor2_kind2c_chain_up_state(self); break; /* kind $2C */
    case 0x01E540u: sor2_kind2c_broke_free_state(self, d3); break; /* kind $2C */
    case 0x020258u: sor2_kind32_held_behind_state(self); break; /* kind $32 (table $01F626) */
    case 0x01FD6Eu: sor2_kind32_hop_back_state(self); break; /* kind $32 */
    case 0x02034Eu: sor2_kind32_lifted_state(self); break; /* kind $32 */
    case 0x01E6CCu: sor2_kind30_appear_state(self); break; /* kind $30 (table $01E674) */
    case 0x0135F6u: sor2_kind38_jump_state(self, d3); break; /* kind $26 (table $012948) */
    case 0x0129DAu: sor2_kind38_start_state(self); break; /* kind $26 (table $012948) */
    case 0x01201Au: sor2_kind36_walk_state(self); break; /* kind $24 (table $011DB0) */
    case 0x011E0Cu: sor2_kind36_start_state(self); break; /* kind $24 (table $011DB0) */
    case 0x01AD20u: sor2_kind16_fight_state(self); break; /* kinds $16, $34, $36 (table $01A976) */
    case 0x01AA0Eu: return sor2_kind16_setup_state(self, d3); /* kinds $16, $34, $36 */
    case 0x01A86Eu: sor2_kind20_leap_back_state(self, d3); break; /* kind $20 (table $0199C0) */
    case 0x01A8CCu: sor2_kind20_rise_from_below_state(self); break; /* kind $20 (table $0199C0) */
    case 0x01339Cu: sor2_kind26_hold_repeat_state(self, d3); break; /* kind $26 (table $012948) */
    case 0x012560u: sor2_kind24_held_behind_state(self); break; /* kind $24 (table $011DB0) */
    case 0x012462u: sor2_kind24_break_free_state(self, d3); break; /* kind $24 (table $011DB0) */
    case 0x01A3FEu: sor2_kind20_slow_rise_state(self); break; /* kind $20 state $22 (table $0199C0) */
    case 0x01E5C4u: sor2_kind2c_drop_in_land_state(self); break; /* kind $2C state $28 (table $01D58E) */
    case 0x01FF0Cu: sor2_kind32_thrown_landing_state(self); break; /* kind $32 state $24 (table $01F626) */
    default: sor2_outside_slice(handler); break;
    }
    return d3;
}

/*
 * $00DD9E, the tail of $00DD76 that $00DD8A falls into. Each of the six objects at $FFF100: with a nonzero state (+$00 &
 * $0FFE), +$50 counts down to 0, the shown health +$A8 steps toward +$80
 * (-1 when +$80 is below it, signed; +2 when above), and the handler runs:
 * the long at the kind's table + state * 2 - 4, the kind's table the long
 * at $00DDF0 + (+$0C & $0FFE) * 2 (kinds $1C, $28, $2A and $2E have
 * $00DE68, an RTS, and no table). Then bit 4 of +$DE is cleared; when it
 * was clear, $00EDDC moves the object in the walkable area. `d3` is the
 * D3.B the first handler gets; $00EDDC leaves its edge flag in D3.B for
 * the next. When bit 4 was set the D3.B the handler leaves goes on to the
 * next handler (run_handler returns it; handlers that leave none return
 * the one they got).
 * The A2 a handler leaves is the object the clear, the area move and the
 * next step (+$100) use: every handler leaves its own, but kind $14's
 * pair removal ($01D1F8) can leave another.
 * Returns the D3.B the last handler or $00EDDC leaves, the D6.W and D7.W
 * the last $00EDDC leaves (`left`'s when none runs) and `left`'s A6: what
 * a handler leaves in D6, D7 and A6 is not returned (see sor2_enemy_pass);
 * `loose` marks where that happened.
 */
static sor2_left_t enemy_pass(sor2_left_t left) {
    uint8_t d3 = left.d3;
    uint32_t self = ENEMY_FIRST;
    for (unsigned i = 0; i < ENEMY_COUNT; i++, self += ENEMY_STRIDE) {
        const uint16_t state = (uint16_t)(sor2_r16(self + OBJ_STATE) & 0x0FFEu);
        if (state != 0u) {
            const uint16_t k = (uint16_t)((sor2_r16(self + OBJ_KIND) & 0x0FFEu) * 2u);
            const uint32_t table = sor2_be32(sor2_data(KIND_TABLES + k, 4u));
            const uint16_t count = sor2_r16(self + OBJ_COUNT_50);
            if (count != 0u) sor2_w16(self + OBJ_COUNT_50, (uint16_t)(count - 1u));
            const int16_t life = (int16_t)sor2_r16(self + OBJ_LIFE);
            const int16_t shown = (int16_t)sor2_r16(self + OBJ_SHOWN);
            if (life < shown) {
                sor2_w16(self + OBJ_SHOWN, (uint16_t)(shown - 1));
            } else if (life > shown) {
                sor2_w16(self + OBJ_SHOWN, (uint16_t)(shown + 2));
            }
            if (table == NO_TABLE) {
                sor2_outside_slice(NO_TABLE);
            } else {
                const uint32_t slot = table + (uint32_t)(int32_t)(int16_t)(uint16_t)(state * 2u) - 4u;
                const uint32_t handler = sor2_be32(sor2_data(slot, 4u));
                /* Kind $14's $01CC2C and $01CE98 can leave another A2
                 * (the pair's removal, $01D1F8): the rest of this pass
                 * then runs from it, as on the 68000. */
                if (handler == 0x01CC2Cu) {
                    self = sor2_kind14_wait_turn(self, d3);
                } else if (handler == 0x01CE98u) {
                    self = sor2_kind14_leave(self, d3);
                } else {
                    d3 = run_handler(self, handler, d3);
                    left.d3 = d3;
                }
                left.loose |= SOR2_LOOSE_D6_D7;
                if (handler == 0x01446Au || handler == 0x014A42u || handler == 0x014E16u) left.loose |= SOR2_LOOSE_A6;
            }
        }
        const uint8_t de = sor2_r8(self + OBJ_FLAGS_DE);
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(de & ~0x10u));
        if ((de & 0x10u) == 0u) {
            const sor2_area_t r = sor2_move_in_area(self);
            d3 = r.on_edge;
            left.d3 = r.on_edge;
            left.d6 = r.d6;
            left.d7 = r.d7;
            left.loose &= (uint8_t)~SOR2_LOOSE_D6_D7;
        }
    }
    return left;
}

/*
 * @routine $00DD76
 *
 * The enemy pass at a section's start: $FFFCD0 = $FFFF while the
 * section's scripts run ($00DE6A), then $32, and the pass ($00DD9E).
 * `d3` is the caller's D3.B. Its callers read no register it leaves.
 */
void sor2_enemy_pass_start(uint8_t d3) {
    sor2_w16(ENEMY_LIMIT, 0xFFFFu);
    d3 = sor2_section_scripts(d3);
    sor2_w16(ENEMY_LIMIT, 0x32u);
    const sor2_left_t left = {d3, 0u, 0u, 0u, 0u, 0u};
    (void)enemy_pass(left);
}

/*
 * @routine $00DD8A
 *
 * One frame of the enemies: when $FFFC4D is set it is cleared and every
 * enemy knocked down ($00E526); the section's scripts ($00DE6A); the pass
 * ($00DD9E). `in` holds the caller's D3.B, D6.W, D7.W and A6. It returns
 * the ones the pass leaves, which the stage frame's area flow reads: D3.B,
 * D6.W and D7.W as the last area move ($00EDDC) leaves them, and A6 as
 * `in`. Not returned: what a handler leaves when no area move follows it
 * (the last objects with +$DE bit 4 set: D6, D7) or at all (A6: the
 * palette handlers $01446A, $014A42 and $014E16 leave it past their
 * palette), and the D3 $00DE6A and the handlers leave for the next one
 * (docs/known_unknowns.md); `loose` marks those (SOR2_LOOSE_*). Its
 * callers read no other register it leaves.
 */
sor2_left_t sor2_enemy_pass(sor2_left_t in) {
    if (sor2_r8(KNOCK_ALL) != 0u) {
        sor2_w8(KNOCK_ALL, 0u);
        sor2_enemies_knock_all();
    }
    in.d3 = sor2_section_scripts(in.d3);
    return enemy_pass(in);
}
