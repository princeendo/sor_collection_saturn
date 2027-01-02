#ifndef SOR3_B002_H
#define SOR3_B002_H

/* Batch 2: the pads, small copies, the palette, the random number, the frame wait and an
 * object's sprites. */
#include "sor3_game.h"

uint32_t sor3_cells_rows(uint32_t src, uint32_t command, uint16_t rows, uint16_t columns); /* $000C52 */
uint32_t sor3_cells_fill(uint16_t cell, uint32_t command, uint16_t rows, uint16_t columns); /* $000C72 */
uint32_t sor3_jp_pad_read(uint32_t pad, uint32_t port, uint32_t demo);      /* JP $001FAE */
uint8_t sor3_pad_put(uint32_t pad, uint8_t up);                         /* $000EE4 */
uint16_t sor3_pad_demo(uint16_t up, uint32_t demo);                     /* $000F06 */
void sor3_sprites_none(void);                                           /* $000C2A */
uint32_t sor3_cells_add(uint32_t src, uint32_t command, uint16_t rows, uint16_t columns, uint16_t add); /* $000C92 */
bool sor3_pad_shake(uint32_t record, uint16_t place);                   /* $000F46 */
void sor3_fill16(uint32_t to, uint32_t value);                          /* $00107A */
void sor3_vdp_fill32(uint32_t value);                                   /* $0010B4 */
void sor3_copy32(uint32_t src, uint32_t dst);                           /* $0010F6 */
void sor3_vdp_copy80(uint32_t src);                                     /* $001120 */
uint32_t sor3_random(void);                                             /* $00114A */
uint32_t sor3_colours(uint32_t src);                                    /* $001180 */
void sor3_wait_frame(void);                                             /* $0011B8 */
void sor3_object_draw(uint32_t object);                                 /* $001A98 */
void sor3_sprites(uint32_t object, uint32_t parts, uint32_t count, uint16_t x, uint16_t y); /* $001B48 */
void sor3_sprites_flipped(uint32_t object, uint32_t parts, uint32_t count, uint16_t x, uint16_t y); /* $001BBE */

#endif
