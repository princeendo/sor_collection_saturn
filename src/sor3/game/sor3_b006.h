#ifndef SOR3_B006_H
#define SOR3_B006_H

/* Batch 6: the player's special moves by the pad, his tiles, and the table of the best ten. */
#include "sor3_game.h"

bool sor3_players_idle(void);                   /* $00E4B4 */
void sor3_player_e500(uint32_t object);         /* $00E500 */
void sor3_player_e66c(uint32_t object);         /* $00E66C */
void sor3_player_e68a(uint32_t object);         /* $00E68A */
void sor3_name_letter_draw(uint32_t object);    /* $00EF04, $00FF4A */
void sor3_score_keep(uint32_t object);          /* $00F0F6 */
bool sor3_score_ranks(uint32_t object);         /* $00F148 */
void sor3_player_f7b6(uint32_t object);         /* $00F7B6 */
void sor3_player_f7b8(uint32_t object);         /* $00F7B8 */
unsigned sor3_player_f914(uint32_t object);     /* $00F914: how many callers to leave */
void sor3_player_tiles(uint32_t object, uint32_t command); /* $010006 */

/* A player's special moves by the pad. `pads` is the pads' word, `held` the same word with what the
 * move in progress hides from the rest. Each returns how many callers to leave. */
unsigned sor3_player_input(uint32_t object, uint32_t pressed, uint16_t pads, uint16_t *held); /* $00F9CA */

unsigned sor3_input_ahead_twice(uint32_t object, uint16_t pads, uint16_t *held);      /* $00FA36, $00FB2A, $00FC08 */
unsigned sor3_input_down_ahead(uint32_t object, uint16_t pads, uint16_t *held);       /* $00FA64 */
unsigned sor3_input_back_down_ahead(uint32_t object, uint16_t pads, uint16_t *held);  /* $00FA9A */
unsigned sor3_input_ahead_up(uint32_t object, uint16_t pads, uint16_t *held);         /* $00FB5A */
unsigned sor3_input_down_ahead_up(uint32_t object, uint16_t pads, uint16_t *held);    /* $00FB8A */
unsigned sor3_input_ahead_down(uint32_t object, uint16_t pads, uint16_t *held);       /* $00FC38 */
unsigned sor3_input_up_ahead_back(uint32_t object, uint16_t pads, uint16_t *held);    /* $00FC68 */
unsigned sor3_input_up_back_ahead(uint32_t object, uint16_t pads, uint16_t *held);    /* $00FCF2 */
unsigned sor3_input_back_up(uint32_t object, uint16_t pads, uint16_t *held);          /* $00FD44 */

#endif
