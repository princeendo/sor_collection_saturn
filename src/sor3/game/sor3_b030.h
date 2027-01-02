/* Batch 30: blows, holds and boxes that all enemies, things and players share. */
#ifndef SOR3_B030_H
#define SOR3_B030_H

#include "sor3_game.h"

uint16_t sor3_random_below_22fb2(uint16_t n);                           /* $022FB2: 0 for 0 */
/* $023008: which, or 0. `left` is D1 and D2, which it changes only if a thing lies there: row
 * $02A788 has its distance and way to another in them and goes on with what is left. */
uint32_t sor3_thing_reached_23008(uint32_t object, uint16_t left[2]);
void sor3_foe_lies_dead_2330c(uint32_t object);                         /* $02330C */
void sor3_part_falls_240e6(uint32_t object);                            /* $0240E6 */
void sor3_object_boxes_24272(uint32_t object);                          /* $024272 */
/* $0248E8: take hold of one of the objects from `from` on, `more` behind it. Returns the one
 * held or, if there was none, the slot after the last; the caller writes there. */
uint32_t sor3_hold_one_248e8(uint32_t object, uint32_t from, uint16_t more);
bool sor3_hold_it_24990(uint32_t object, uint32_t other);               /* $024990 */
unsigned sor3_hold_begins_24c58(uint32_t object);                       /* $024C58: callers to leave */
void sor3_thing_cry_25148(uint32_t object);                             /* $025148 */
uint32_t sor3_thing_touched_25226(uint32_t object);                     /* $025226: which, or 0 */
/* $02556E: `before` is what D3 held. The original sets its low byte only and compares the word;
 * in its callers D3 is the right or near border of the box that was hit. */
void sor3_blow_sound_2556e(uint32_t object, uint16_t before);
bool sor3_blow_quiet_255c6(uint32_t object, uint32_t other);            /* $0255C6 */
bool sor3_blow_reaches_player_25602(uint32_t object);                   /* $025602 */
void sor3_foe_thrown_26328(uint32_t object);                            /* $026328 */

#endif
