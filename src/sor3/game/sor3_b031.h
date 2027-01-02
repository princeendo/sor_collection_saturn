/* Batch 31: states of several kinds of enemy: a ride and a jump off it, holds, copies. */
#ifndef SOR3_B031_H
#define SOR3_B031_H

#include "sor3_game.h"

void sor3_foe_rides_2653a(uint32_t object);                             /* $02653A */
void sor3_foe_thrown_far_26c5c(uint32_t object);                        /* $026C5C */
/* $026D1C: `frames` between two sounds. The USA's always waits 10, whatever its callers want. */
void sor3_steps_sound_26d1c(uint32_t object, uint16_t frames);
void sor3_foe_bounces_26d44(uint32_t object);                           /* $026D44 */
bool sor3_first_away_26dec(void);                                       /* $026DEC */
void sor3_foe_lets_fly_27526(uint32_t object);                          /* $027526 */
void sor3_foe_start_2777a(uint32_t object);                             /* $02777A */
void sor3_foe_runs_27a0a(uint32_t object);                              /* $027A0A */
void sor3_part_end_27c88(uint32_t object);                              /* $027C88, $027DE8 */
unsigned sor3_flown_out_27cc6(uint32_t object);                         /* $027CC6: callers to leave */
void sor3_jp_part_drop_28fac(uint32_t object);                          /* JP $028FAC */
void sor3_part_held_285ac(uint32_t object);                             /* $0285AC */
uint16_t sor3_step_to_28cf4(uint32_t object, uint32_t other);           /* $028CF4: 0 to 7 */
uint32_t sor3_nearest_of_28de0(uint32_t object, uint16_t kind);         /* $028DE0: which, or 0 */
void sor3_foe_darts_295b8(uint32_t object);                             /* $0295B8 */
void sor3_copy_start_2c580(uint32_t object, uint32_t copy);             /* $02C580, $02C924 */

#endif
