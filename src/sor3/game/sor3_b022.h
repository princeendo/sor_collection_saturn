#ifndef SOR3_B022_H
#define SOR3_B022_H

/* Batch 22, so far only sor3_screen_b022_cold.c. */
#include "sor3_game.h"

/* Returns how many callers to leave: 1 without a button. Else `button` is 0, 2, 4 or 6. */
unsigned sor3_name_buttons(uint16_t *column, uint16_t *button);         /* $04C720 */
/* Both return the command for the next cell. */
uint32_t sor3_name_letter(uint8_t letter, uint8_t *ended, uint32_t font, uint32_t command, uint16_t cell); /* $04CB28 */
uint32_t sor3_score_digit(uint32_t *rest, uint32_t unit, uint32_t command, uint16_t cell); /* $04CB52 */
void sor3_screen_4cf00(void);                                           /* $04CF00 */

#endif
