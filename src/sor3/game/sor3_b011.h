#ifndef SOR3_B011_H
#define SOR3_B011_H

/* Batch 11, so far only sor3_foe_b011_cold.c. */
#include "sor3_game.h"

void sor3_foe_rise(uint32_t object);                                    /* $01BCD2 */
void sor3_foe_1bdb2(uint32_t object);                                   /* $01BDB2 */
uint32_t sor3_foe_steps(int32_t distance, uint32_t shift, uint16_t step); /* $01BF14 */
void sor3_foe_carry(uint32_t object);                                   /* $01C8F6 */
void sor3_foe_carried(uint32_t object);                                 /* $01CB0C */
void sor3_foe_1d910(uint32_t object);                                   /* $01D910 */

#endif
