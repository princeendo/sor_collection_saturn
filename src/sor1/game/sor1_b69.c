/* Batch 69: the frame of the objects. */
#include "sor1_game.h"

enum {
    PLAYER_1 = 0xFFB800, PLAYER_2 = 0xFFB880, OBJECTS = 0xFFB900, OBJECT = 0x80, MODE = 0xFFFF00,
    LISTS = 0xFFE200, LISTS_LAST = 0xFFE9E0, LIST = 0x20, SPRITES = 0xFFDA00
};

uint16_t sor1_left_d2;

/* @inside $00ADA4: the routine of an object's type, from the table at $00B236 ($90 and up in the
 * next 64 KiB). The types left out do nothing ($00B36A). */
static void object_step(uint32_t object) {
    switch (sor1_r8(object)) {
    case 0x01u: sor1_player_frame(object); break;
    case 0x04u: sor1_credits_man(object); break;
    case 0x05u: sor1_police_car(object); break;
    case 0x06u: sor1_select_mark(object); break;
    case 0x07u: sor1_select_character(object); break;
    case 0x08u: sor1_weapon_5c1e(object); break;
    case 0x09u: sor1_weapon_6114(object); break;
    case 0x0Au: sor1_weapon_61f6(object); break;
    case 0x0Bu: sor1_weapon_6226(object); break;
    case 0x0Cu: sor1_weapon_6256(object); break;
    case 0x0Du: sor1_rockets(object); break;
    case 0x0Eu: sor1_napalm(object); break;
    case 0x0Fu: sor1_player_out(object); break;
    case 0x10u: sor1_name_entry(object); break;
    case 0x11u: sor1_box_6af4(object); break;
    case 0x12u: sor1_blown(object); break;
    case 0x13u: sor1_object_6ddc(object); break;
    case 0x14u: sor1_drop(object); break;
    case 0x15u: sor1_object_760c(object); break;
    case 0x16u: sor1_object_7214(object); break;
    case 0x17u: sor1_faller(object); break;
    case 0x18u: sor1_box_70c4(object); break;
    case 0x19u: sor1_box_6c84(object); break;
    case 0x1Au: sor1_wall(object); break;
    case 0x1Bu: sor1_box_7370(object); break;
    case 0x1Cu: sor1_box_7448(object); break;
    case 0x1Du: sor1_box_746a(object); break;
    case 0x1Eu: sor1_weapon_piece(object); break;
    case 0x1Fu: sor1_box_7cbc(object); break;
    case 0x20u: sor1_enemy_type_20(object); break;
    case 0x21u: sor1_enemy_type_21(object); break;
    case 0x22u: case 0x32u: sor1_enemy_type_22(object); break;
    case 0x23u: sor1_enemy_type_23(object); break;
    case 0x24u: sor1_enemy_type_24(object); break;
    case 0x25u: sor1_enemy_type_25(object); break;
    case 0x26u: sor1_enemy_type_26(object); break;
    case 0x27u: sor1_enemy_type_27(object); break;
    case 0x28u: sor1_enemy_thing(object); break;
    case 0x29u: sor1_car_blow(object); break;
    case 0x2Au: sor1_enemy_type_2a(object); break;
    case 0x30u: sor1_boss_pair_one(object); break;
    case 0x31u: sor1_object_33b(object); break;
    case 0x33u: sor1_boss_chair(object); break;
    case 0x34u: sor1_shaker(object); break;
    case 0x35u: sor1_boss_fight(object); break;
    case 0x36u: sor1_shot(object); break;
    case 0x37u: sor1_shot_piece(object); break;
    case 0x38u: sor1_bounce_away(object); break;
    case 0x39u: sor1_boss_pair(object); break;
    case 0x3Eu: sor1_object_673c(object); break;
    case 0x3Fu: sor1_pickup_score(object); break;
    case 0x40u: sor1_pickup_score_2(object); break;
    case 0x41u: sor1_box_791a(object); break;
    case 0x42u: sor1_press(object); break;
    case 0x43u: sor1_press_part(object); break;
    case 0x44u: sor1_object_7644(object); break;
    case 0x45u: sor1_barrel(object); break;
    case 0x46u: sor1_window(object); break;
    case 0x47u: sor1_pickup_strength(object); break;
    case 0x48u: sor1_go_sign(object); break;
    case 0x49u: sor1_short_lived(object); break;
    case 0x4Au: sor1_shadow(object); break;
    case 0x4Bu: sor1_pickup_quarter(object); break;
    case 0x4Cu: sor1_pickup_life(object); break;
    case 0x4Du: sor1_blower(object); break;
    case 0x4Eu: sor1_object_71dc(object); break;
    case 0x4Fu: sor1_pickup_special(object); break;
    case 0x50u: sor1_object_7d4a(object); break;
    case 0x51u: sor1_object_7d7a(object); break;
    case 0x52u: sor1_object_7df0(object); break;
    case 0x53u: sor1_object_7e20(object); break;
    case 0x54u: sor1_stack(object); break;
    case 0x55u: sor1_boss_55_step(object); break;
    case 0x56u: sor1_boss_56_step(object); break;
    case 0x57u: sor1_boss_57_step(object); break;
    case 0x58u: sor1_boss_58_step(object, sor1_left_d2); break;
    case 0x60u: sor1_words_left(object); break;
    case 0x61u: sor1_story_line_1_up(object); break;
    case 0x62u: sor1_story_scene_end(object); break;
    case 0x63u: sor1_story_two_colours(object); break;
    case 0x64u: sor1_words_lines(object); break;
    case 0x65u: sor1_words_rise(object); break;
    case 0x66u: sor1_story_sprite_1(object); break;
    case 0x67u: sor1_story_sprite_2(object); break;
    case 0x68u: sor1_story_sprite_3(object); break;
    case 0x69u: sor1_players_show(object); break;
    case 0x6Au: sor1_players_text(object); break;
    case 0x6Bu: sor1_players_apart(object); break;
    case 0x6Cu: sor1_story_scene(object); break;
    case 0x6Du: sor1_story_b_left(object); break;
    case 0x6Eu: sor1_title_6e(object); break;
    case 0x6Fu: sor1_title_6f(object); break;
    case 0x70u: sor1_title_tiles(object); break;
    case 0x71u: sor1_story_flash_2(object); break;
    case 0x72u: sor1_story_flash_3(object); break;
    case 0x73u: sor1_story_flash_1(object); break;
    case 0x74u: sor1_story_a_right(object); break;
    case 0x75u: sor1_title_75(object); break;
    case 0x76u: sor1_title_76(object); break;
    case 0x77u: sor1_title_77(object); break;
    case 0x78u: sor1_title_78(object); break;
    case 0x79u: sor1_colours_turn(object); break;
    case 0x7Au: sor1_title_7a(object); break;
    case 0x7Bu: sor1_title_7b(object); break;
    case 0x7Cu: sor1_title_7c(object); break;
    case 0x7Du: sor1_story_flash_0(object); break;
    case 0x7Eu: sor1_title_texts(object); break;
    case 0x7Fu: sor1_story_darken(object); break;
    case 0x80u: sor1_title_80(object); break;
    case 0x81u: sor1_title_81(object); break;
    case 0x82u: sor1_story_82(object); break;
    case 0x83u: sor1_story_83(object); break;
    case 0x84u: sor1_story_text(object); break;
    case 0x85u: sor1_story_85(object); break;
    case 0x86u: sor1_story_86(object); break;
    case 0x87u: sor1_story_87(object); break;
    case 0x88u: sor1_title_88(object); break;
    case 0x89u: sor1_story_89(object); break;
    case 0x8Au: sor1_story_8a(object); break;
    case 0x8Bu: sor1_story_8b(object); break;
    case 0x8Cu: sor1_story_8c(object); break;
    case 0x8Du: sor1_story_8d(object); break;
    case 0x8Eu: sor1_title_8e(object); break;
    case 0x96u: sor1_boss_part_96_step(object); break;
    case 0x97u: sor1_boss_part_97_step(object); break;
    case 0x98u: sor1_part_step(object); break;
    case 0x99u: sor1_boss_copy_step(object); break;
    default: break;
    }
    sor1_companion(object);
}

/* @inside $00AE96: the sprites: the ones at $00AF36 with $FFFA04 set, the messages, then the draw
 * lists from the front ($FFE9E0) to the back, each emptied. Returns the object drawn last, or
 * `drawn` when the lists are empty. */
static uint32_t sprites_build(uint32_t drawn) {
    uint32_t next = SPRITES;
    sor1_w8(0xFFFA02u, 0u);
    sor1_w8(0xFFFA03u, 0x4Fu);
    if (sor1_r8(0xFFFA04u) != 0u) {
        sor1_copy16(0x00AF36u, next);
        next += 16u;
        sor1_w8(0xFFFA03u, 0x4Du);
        sor1_w8(0xFFFA02u, 2u);
    }
    sor1_w16(0xFFFB04u, (uint16_t)sor1_message_sprites(next));
    for (uint32_t list = LISTS_LAST; list >= LISTS; list -= LIST) {
        if (sor1_r16(list) == 0u) continue;
        sor1_draw_list_sort(list);
        uint32_t at = list;
        do {
            at += 2u;
            drawn = 0xFF0000u | sor1_r16(at);
            sor1_object_draw(drawn);
            sor1_w16(list, (uint16_t)(sor1_r16(list) - 2u));
        } while (sor1_r16(list) != 0u);
    }
    sor1_w32(0xFF0000u | sor1_r16(0xFFFB04u), 0u);
    return drawn;
}

/* @inside $00AE10: 66 objects from `object`: a step, then the draw list; then the sprites.
 * Returns the object drawn last, as A0 has it in the original: the end of the 66 objects when
 * none is drawn. */
static uint32_t objects_frame(uint32_t object) {
    const uint32_t end = object + 66u * OBJECT;
    for (; object < end; object += OBJECT) {
        if (sor1_r8(object) == 0u) continue;
        object_step(object);
        sor1_draw_list_add(object);
    }
    sor1_w8(0xFFFA1Bu, sor1_r8(0xFFFA1Bu) & 0xFEu);
    return sprites_build(end);
}

/* @inside $00AE8E: the same from the first player's object, without the players' own work. */
void sor1_objects_frame_all(void) { (void)objects_frame(PLAYER_1); }

/* @routine $00AD8E
 * A frame in play: the players' steps, their blows and the planes' scroll (modes $14 and $16), what they push against and
 * the street's edges, a frame's wait, their buttons, then the other objects and the sprites.
 * Returns the object drawn last ($01087A writes through it), or $FFDA00, the end of the
 * objects, when none is drawn: the original has either in A0. */
uint32_t sor1_objects_frame(void) {
    sor1_w8(0xFFFA75u, 0u);
    sor1_w16(0xFFFB56u, 0xFB72u);
    if (sor1_r8(PLAYER_1) != 0u) object_step(PLAYER_1);
    if (sor1_r8(PLAYER_2) != 0u) object_step(PLAYER_2);
    const uint16_t mode = sor1_r16(MODE);
    if (mode == 0x14u || mode == 0x16u) {
        sor1_player_blows();
        sor1_planes_step();
    }
    sor1_players_push_out();
    sor1_players_edges();
    sor1_frame_wait_short();
    sor1_w16(0xFFB854u, sor1_r16(0xFFFC04u));
    sor1_w16(0xFFB8D4u, sor1_r16(0xFFFC08u));
    sor1_w8(0xFFFA47u, sor1_r8(0xFFFC05u));
    sor1_w8(0xFFFA48u, sor1_r8(0xFFFC09u));
    sor1_draw_list_add(PLAYER_1);
    sor1_draw_list_add(PLAYER_2);
    return objects_frame(OBJECTS);
}
