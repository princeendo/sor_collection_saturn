#ifndef SOR3_B009_H
#define SOR3_B009_H

/* Batch 9: states and effects of the bosses whose frame is $013F86. */
#include "sor3_game.h"

void sor3_foe_swing_15320(uint32_t object);                             /* $015320 */
void sor3_foe_15508(uint32_t object);                                   /* $015508 */
void sor3_foe_15792(uint32_t object);                                   /* $015792 */
void sor3_foe_15d94(uint32_t object);                                   /* $015D94 */
void sor3_foe_swap_15df4(uint32_t object);                              /* $015DF4 */
bool sor3_player_down_16026(uint32_t player);                           /* $016026 */
void sor3_foe_next_1623c(uint32_t object);                              /* $01623C */
void sor3_tiles_row_1631e(uint32_t tiles, uint16_t y, uint32_t keep, uint32_t set); /* $01631E */
bool sor3_foe_fall_165a6(uint32_t object);                              /* $0165A6: true on the ground */
bool sor3_foe_fall_165ea(uint32_t object);                              /* $0165EA: the same */
void sor3_foe_jump_1665c(uint32_t object, uint32_t speeds);             /* $01665C */
void sor3_foe_aim_16762(uint32_t object);                               /* $016762 */
void sor3_foe_colours_16a04(uint32_t object);                           /* $016A04 */
void sor3_foe_16a9a(uint32_t object);                                   /* $016A9A */
bool sor3_tiles_apart_16ac0(uint32_t object);                           /* $016AC0: true after six steps */
bool sor3_tiles_together_16bfc(void);                                   /* $016BFC: the same */
void sor3_foe_palette_16da0(void);                                      /* $016DA0 */
/* `less_one` longwords less one. Returns how many bytes it went on in both. */
uint32_t sor3_tiles_mask_170ca(uint32_t to, uint32_t from, uint16_t less_one); /* $0170CA */

#endif
