#ifndef SOR3_B010_H
#define SOR3_B010_H

/* Batch 10: a picture made of a shape and the stage behind it, and states of the kinds that
 * $017ED8 and $018DD2 handle. */
#include "sor3_game.h"

/* A shape in work RAM whose dots are filled with the stage's tiles. The run leaves `list`,
 * `to` and `shape` behind what it has read and written, for the next run. */
typedef struct {
    uint32_t map;         /* the stage's map, at the picture's corner */
    uint32_t list;        /* in the cartridge: a word a column, its distance from `map` */
    uint32_t to;          /* the picture's tiles */
    uint32_t shape;       /* the shape's tiles: 0xF for a dot that is filled */
    uint32_t left, right; /* the bits that the left and the right one of two tiles give */
} sor3_fill_t;
/* `turn`: by how many bits the dots go to the left, round the longword. The original has four
 * routines for it, chosen by eighths: $0173A0 turns by D7, $01741C by 16 - D7, $01749C by
 * 16 + D7, $01751C by 32 - D7. */
void sor3_shape_fill(sor3_fill_t *fill, uint16_t last_column, uint32_t turn);

uint32_t sor3_part_record(uint32_t part);   /* $017DD8, $017DF0 */
void sor3_frame_palette(uint32_t object);   /* $017E00 */
uint16_t sor3_parts_empty(void);            /* $017EBC */
void sor3_foe_17f68(uint32_t object);       /* $017F68 */
void sor3_foe_18128(uint32_t object);       /* $018128 */
void sor3_foe_189aa(uint32_t object);       /* $0189AA */
void sor3_foe_18e9a(uint32_t object);       /* $018E9A */
void sor3_foe_1939c(uint32_t object);       /* $01939C */
void sor3_foe_193e0(uint32_t object);       /* $0193E0 */
void sor3_foe_194b4(uint32_t object);       /* $0194B4 */
void sor3_foe_19c54(uint32_t object);       /* $019C54, $019C56 */
void sor3_foe_19e7a(uint32_t object);       /* $019E7A */
void sor3_foe_1a58e(uint32_t object);       /* $01A58E */

#endif
