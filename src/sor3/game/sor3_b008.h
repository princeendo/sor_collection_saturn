#ifndef SOR3_B008_H
#define SOR3_B008_H

/* Batch 8: small things, what is held, Japan's opening picture, and a few states of a boss. */
#include "sor3_game.h"

/* Returns how many callers to leave. */
unsigned sor3_thing_fall_120e4(uint32_t object);                        /* $0120E4 */
void sor3_thing_blink_121f4(uint32_t object);                           /* $0121F4 */
void sor3_piece_start_12240(uint32_t object);                           /* $012240 */
void sor3_held_12496(uint32_t object);                                  /* $012496 */
void sor3_foe_140d6(uint32_t object);                                   /* $0140D6 */
void sor3_foe_start_14202(uint32_t object);                             /* $014202 */
void sor3_foe_walk_14af8(uint32_t object);                              /* $014AF8 */
void sor3_foe_shake_14d14(uint32_t object);                             /* $014D14 */
void sor3_foe_fly_14d5c(uint32_t object);                               /* $014D5C */

void sor3_jp_planes_14354(uint16_t set);                                /* JP $014354 */
/* `rows` and `columns` are less one. */
void sor3_jp_rows_1439e(uint32_t src, uint32_t command, uint16_t rows, uint16_t columns); /* JP $01439E */
void sor3_jp_fill_143be(uint16_t cell, uint32_t command, uint16_t rows, uint16_t columns); /* JP $0143BE */
/* These four: true when there is nothing left to do. */
bool sor3_jp_open_14230(void);                                          /* JP $014230 */
bool sor3_jp_slide_14938(void);                                         /* JP $014938 */
bool sor3_jp_darker_144e0(uint32_t colours, uint8_t wait);              /* JP $0144E0 */
bool sor3_jp_fade_14542(uint32_t goal, uint32_t colours, uint32_t from, uint8_t wait); /* JP $014542 */
bool sor3_jp_fade_145d6(uint32_t goal, uint32_t colours, uint8_t wait); /* JP $0145D6 */

#endif
