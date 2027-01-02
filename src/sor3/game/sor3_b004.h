#ifndef SOR3_B004_H
#define SOR3_B004_H

/* Batch 4: a level's edge, the sound requests, the line of numbers and bars, the points that bring
 * a life, the letters that fly in at a level's start and the points at its end. */
#include "sor3_game.h"

/* What a level's edge does to an object: nothing, it is thrown off, or it has to go back. */
typedef enum { SOR3_EDGE_FREE, SOR3_EDGE_THROWN, SOR3_EDGE_BACK } sor3_edge_t;
sor3_edge_t sor3_level_edge(uint32_t object, uint16_t x, uint16_t y, uint16_t *back); /* $002F40 */
void sor3_sound_queue(uint32_t request);                   /* $00326E */
void sor3_points(uint32_t points, uint16_t cell);          /* $003BE8 */
void sor3_player_bar(uint32_t player, uint16_t cell);      /* $003DA6 */
void sor3_foe_bar(uint32_t player, uint16_t cell);         /* $003E62 */
void sor3_points_life(uint32_t player);                    /* $004496 */
int32_t sor3_wave(uint16_t angle);                         /* $00452A */
uint32_t sor3_letter_start(uint32_t object, uint32_t from); /* $0048A8 */
void sor3_letter_leave(uint32_t object);                   /* $004C04 */
void sor3_letter_wait(uint32_t object);                    /* $004C46 */
void sor3_letter_end(uint32_t object);                     /* $004D96 */
void sor3_bonus_add(uint32_t player);                      /* $005116 */
void sor3_bonus_level(uint32_t player);                    /* $0052AA */
void sor3_bonus_health(uint32_t player);                   /* $0052D8 */
void sor3_bonus_time(uint32_t player);                     /* $005326 */

#endif
