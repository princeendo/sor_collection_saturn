#ifndef SOR3_B024_H
#define SOR3_B024_H

/* Batch 24: the count of the bonus, the battle mode's texts and numbers, the choice of buttons, and
 * states of the players. */
#include "sor3_game.h"

bool sor3_bonus_step_00514a(uint32_t player);                           /* $00514A: nothing is left */
/* $0057DE, $0072CA: `columns` and `rows` less one. */
void sor3_cells_block_0057de(uint16_t vram, uint16_t cell, uint16_t columns, uint16_t rows);
void sor3_battle_cursor_005d92(uint32_t object);                        /* $005D92 */
void sor3_battle_tiles_007306(void);                                    /* $007306 */
void sor3_big_text_007332(uint16_t vram, uint32_t text);                /* $007332 */
void sor3_big_digit_007382(uint16_t vram, uint16_t digit);              /* $007382 */
void sor3_number_0073d6(uint16_t vram, uint32_t number);                /* $0073D6 */
void sor3_sign_007458(uint16_t vram, uint32_t cells);                   /* $007458 */
void sor3_stage_colours_007ac0(void);                                   /* $007AC0 */
/* D7, with the buttons in the upper half of each byte of its low word. Return it as the player's setting wants it. */
uint32_t sor3_jp_pad_choice_008a4c(uint32_t object, uint32_t pads);     /* JP $008A4C */
uint32_t sor3_pad_choice_007c92(uint32_t object, uint32_t pads);        /* $007C92 */
void sor3_player_00958c(uint32_t object);                               /* $00958C */
void sor3_player_00960e(uint32_t object);                               /* $00960E */
void sor3_player_00c256(uint32_t object);                               /* $00C256 */
unsigned sor3_throw_00cd00(uint32_t object, uint32_t table);            /* $00CD00: callers to leave */
void sor3_player_00cdd0(uint32_t object);                               /* $00CDD0 */
/* What $00CE24 and $00CE7A do alike, with the frame, the state and the table of voices of each. */
void sor3_player_leap_00ce24(uint32_t object, uint16_t frame, uint16_t state, uint32_t voices);
void sor3_player_00ce24(uint32_t object);                               /* $00CE24 */

#endif /* SOR3_B024_H */
