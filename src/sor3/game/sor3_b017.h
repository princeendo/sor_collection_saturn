#ifndef SOR3_B017_H
#define SOR3_B017_H

/* Batch 17: pieces of the stages: shakes, ends of the way, lines of cells to the VDP. */
#include "sor3_game.h"

void sor3_shake(void);                                      /* $0326F8 */
void sor3_no_way_back(void);                                /* $0328A2 */
void sor3_no_way_on(void);                                  /* $0328B6 */
void sor3_go_sign_start(uint32_t object);                   /* $0328CE */
void sor3_go_sign(uint32_t object);                         /* $032944 */
void sor3_way_ends(uint32_t place, uint32_t speed);         /* $0329E4 */
void sor3_way_ends_both(uint32_t place, uint32_t speed);    /* $032A36 */
uint16_t sor3_start_place(void);                            /* $032B8E */
uint32_t sor3_block_cell(uint16_t x, uint16_t y, uint32_t *block); /* $03345C */
void sor3_line_fill(uint32_t command, uint16_t cell);       /* $033494 */
void sor3_column_fill(uint32_t command, uint16_t cell);     /* $0334D2 */
void sor3_line_blocks(uint32_t command, uint32_t cell, uint32_t block); /* $033502 */
void sor3_column_blocks(uint32_t command, uint32_t cell, uint32_t block, uint16_t x); /* $03355E */
uint32_t sor3_line_cells(uint32_t command, uint32_t from, uint16_t add); /* $0335AA */
void sor3_tiles_dissolve(uint32_t from, uint32_t to, uint16_t tiles); /* $03389E: tiles less 1 */
void sor3_colours_35290(void);                              /* $035290 */
void sor3_colours_35306(void);                              /* $035306 */
void sor3_lines_3575c(void);                                /* $03575C */
void sor3_lines_357c0(void);                                /* $0357C0 */
void sor3_cells_35940(void);                                /* $035940 */

#endif
