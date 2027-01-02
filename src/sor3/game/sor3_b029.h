/* Batch 29: what bosses and lone enemies do to those they hold or look for, and dice. */
#ifndef SOR3_B029_H
#define SOR3_B029_H

#include "sor3_b012.h"

void sor3_foe_carries_off_1fc4c(uint32_t object);                       /* $01FC4C */
void sor3_spark_at_20cea(uint32_t object);                              /* $020CEA */
void sor3_double_20d04(uint32_t object);                                /* $020D04 */
void sor3_foe_drops_in_20dc8(uint32_t object);                          /* $020DC8 */
void sor3_bombs_drop_20f0e(uint32_t object);                            /* $020F0E */
/* $020FAA: how many callers to leave. `rest`: the fractions of the place where it goes; the
 * original never sets them and takes what the object before left in the upper halves of D4, D5. */
unsigned sor3_foe_rounds_20faa(uint32_t object, const uint16_t rest[2]);
bool sor3_foe_beaten_211b6(uint32_t object);                            /* $0211B6 */
void sor3_reach_players_21278(uint32_t object);                         /* $021278 */
void sor3_hold_take_21430(uint32_t object, uint32_t other, uint16_t apart); /* $021430 */
void sor3_wall_first_21622(uint32_t object);                            /* $021622 */
void sor3_gone_on_21796(uint32_t object);                               /* $021796, $021816 */
void sor3_wall_hit_217c8(uint32_t object);                              /* $0217C8 */
void sor3_gone_up_21848(uint32_t object);                               /* $021848 */
void sor3_wall_hit_21926(uint32_t object);                              /* $021926 */
uint16_t sor3_way_to_mark_21c76(uint32_t object, sor3_seen_t *seen);    /* $021C76: 0 to 15 */
/* $021D44: false if nobody is there. 4 or 12 for right or left, to be `far` from whom it is
 * after; 0xFFFF if it is. */
bool sor3_keep_apart_21d44(uint32_t object, uint16_t far, uint16_t *to);
void sor3_mark_beside_21e06(uint32_t object, uint32_t other, uint16_t *way); /* $021E06 */
uint16_t sor3_way_beside_21ec6(uint32_t object, uint32_t other, uint16_t beside); /* $021EC6: 0 to 15 */
/* $0229FC. The original leaves the other's place, +$40 and +$44, in D4 and D5: row $026166 goes on
 * to $02622A, which sets only the lower halves and adds the longs to a place in $022C4E. */
void sor3_aim_at_229fc(uint32_t object, uint16_t way, uint32_t other, uint32_t bare[2]);
bool sor3_player1_gone_22a6e(void);                                     /* $022A6E */
unsigned sor3_left_behind_22f82(uint32_t object);                       /* $022F82: callers to leave */
uint16_t sor3_random_below_22f9a(uint8_t n);                            /* $022F9A: 0 for 0 */

#endif
