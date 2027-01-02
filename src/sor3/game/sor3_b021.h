#ifndef SOR3_B021_H
#define SOR3_B021_H

/* Batch 21: screens between the levels, conditions of the enemy lists, and the texts of scenes. */
#include "sor3_b019.h"

void sor3_scenery_043D7A(uint32_t object);
bool sor3_level_listed_044422(void);
void sor3_screen_colour_0444AE(void);
void sor3_screen_object_045F54(uint32_t object);
void sor3_screen_glint_045F9E(void);
void sor3_screen_object_04623A(uint32_t object);
uint32_t sor3_screen_object_046488(uint32_t object, uint32_t list); /* the list's next entry */
void sor3_colours_fade_0468B0(uint16_t part);
void sor3_players_chosen_048442(void);
void sor3_level_chosen_048576(void);
void sor3_screen_object_0485B8(uint32_t object);
void sor3_screen_object_048670(uint32_t object);
void sor3_foe_chosen_04872C(void);

/* Conditions in an enemy list, and what goes on with them: true as long as the list has to wait. */
bool sor3_list_wait_04930C(void);
bool sor3_list_wait_049310(void);
bool sor3_list_wait_049318(void);
bool sor3_list_wait_049324(void);
bool sor3_list_wait_049328(void);
bool sor3_list_wait_04932C(void);
bool sor3_list_wait_049330(void);

void sor3_health_lives_0495BA(uint32_t player);
bool sor3_list_done_04997C(uint32_t entry);
void sor3_foes_clear_049A16(void);
void sor3_title_next_049A52(void);

void sor3_colours_copy_049F22(uint32_t to, uint32_t from, uint32_t size);
void sor3_text_next_049FA4(uint32_t entry);
void sor3_text_cells_jp04AC3C(uint32_t control, uint16_t cell, uint16_t count);
uint32_t sor3_text_line_04A000(uint32_t text, uint32_t control, uint16_t cell, uint16_t count); /* its end */
void sor3_text_clock_04A06C(uint32_t speed);
uint16_t sor3_text_letter_jp04ACAC(uint32_t control, uint16_t cell); /* the next letter's cell */
uint32_t sor3_text_place_04A0D4(uint16_t start); /* $4A0D4 itself: start $100 */
bool sor3_scene_skip_jp04AD2A(void);
void sor3_letters_load_04A126(uint32_t control);
bool sor3_scene_skip_04A16E(void);
void sor3_scene_count_04A58C(void);
void sor3_cells_block_04A7F2(uint32_t control, uint32_t from, uint16_t columns, uint16_t rows);
void sor3_option_number_04AD08(uint16_t look);
void sor3_option_number_04B182(uint16_t look);

#endif
