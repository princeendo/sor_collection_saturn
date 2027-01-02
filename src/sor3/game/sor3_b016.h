#ifndef SOR3_B016_H
#define SOR3_B016_H

/* Batch 16: pieces of the stages: the palette's fades, the queue of DMAs, maps. */
#include "sor3_game.h"

uint16_t sor3_distance(uint32_t object, uint32_t other, uint16_t *way); /* $02FD0C; way: see sor3_b012.h */
void sor3_wait_then_turn(uint32_t object);                  /* $030666 */
void sor3_look_way(uint32_t object, uint32_t right);        /* $030752 */
uint8_t sor3_object_random(uint32_t object);                /* $030764 */
void sor3_give_boxes(uint32_t object);                      /* $030B06 */
void sor3_start_30bd0(uint32_t object);                     /* $030BD0 */
void sor3_start_30c06(uint32_t object);                     /* $030C06 */
void sor3_dma_queue(uint32_t from, uint16_t size, uint16_t to); /* $0311C0 */
void sor3_dma_flush(void);                                  /* $031222 */
void sor3_palette_keep(void);                               /* $031386 */
uint16_t sor3_fade(uint16_t amount, uint16_t from);         /* $0313A2 */
void sor3_fade_keep(uint16_t amount);                       /* $031408 */
void sor3_palette_copy(void);                               /* $03143A */
void sor3_palette_white(void);                              /* $03144C */
void sor3_fade_white(uint16_t amount);                      /* $0314BC */
void sor3_rows_same(void);                                  /* $031AA2 */
void sor3_columns_same(void);                               /* $031AD8 */
void sor3_map_block(uint32_t from, uint32_t to, uint16_t add, uint16_t width, uint16_t height,
                    uint16_t flags);                        /* $031B32: width and height less 1 */
void sor3_map_or(uint32_t from, uint32_t to, uint16_t width, uint16_t height); /* $031B86 */
void sor3_map_mirror(uint32_t from, uint32_t to);           /* $031C54 */
void sor3_map_lines(uint32_t list);                         /* $031C7E */
void sor3_stage_step_word(void);                            /* $031DCC */

#endif
