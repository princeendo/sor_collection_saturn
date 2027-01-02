#ifndef SOR3_B011_H
#define SOR3_B011_H

/* Batch 11: pieces of several enemies' states, in the code from $01A7A0 to $01FDCC. */
#include "sor3_game.h"

void sor3_foe_rise(uint32_t object);                                    /* $01BCD2 */
void sor3_foe_1bdb2(uint32_t object);                                   /* $01BDB2 */
uint32_t sor3_foe_steps(int32_t distance, uint32_t shift, uint16_t step); /* $01BF14 */
void sor3_foe_carry(uint32_t object);                                   /* $01C8F6 */
void sor3_foe_carried(uint32_t object);                                 /* $01CB0C */
void sor3_foe_1d910(uint32_t object);                                   /* $01D910 */

void sor3_foe_1a7a0(uint32_t object);                                   /* $01A7A0 */
void sor3_fade_step(uint32_t from, uint32_t to, uint16_t wait);         /* $01AA0C */
void sor3_foe_1b398(uint32_t object);                                   /* $01B398 */
void sor3_foe_1b9d8(uint32_t object);                                   /* $01B9D8 */
uint32_t sor3_pair_end(uint32_t object);                                /* $01BF8C */
void sor3_pair_part(uint32_t object);                                   /* $01BFB2 */
bool sor3_pair_around(uint32_t object);                                 /* $01C024 */
void sor3_foe_1c0f2(uint32_t object);                                   /* $01C0F2 */
void sor3_foe_1cb6e(uint32_t object);                                   /* $01CB6E */
void sor3_foe_1cbd2(uint32_t object);                                   /* $01CBD2 */
void sor3_foe_1cc6e(uint32_t object);                                   /* $01CC6E */
void sor3_foe_1d558(uint32_t object);                                   /* $01D558 */
void sor3_foe_1d9f0(uint32_t object);                                   /* $01D9F0 */
/* Headings are eighths of a turn, 0 to 7. */
uint16_t sor3_fly_turn(uint32_t object, uint16_t wanted);               /* $01DF1A */
void sor3_fly_speed(uint32_t object);                                   /* $01DF52 */
void sor3_fly_frame(uint32_t object);                                   /* $01DFB6 */
void sor3_foe_1e3ce(uint32_t object);                                   /* $01E3CE */
void sor3_foe_hover(uint32_t object);                                   /* $01EADC */
void sor3_foe_1f638(uint32_t object);                                   /* $01F638 */
void sor3_foe_1f682(uint32_t object);                                   /* $01F682 */
void sor3_foe_lift(uint32_t object, uint32_t other, uint32_t by);       /* $01FDB8 */

#endif
