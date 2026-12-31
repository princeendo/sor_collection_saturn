#ifndef SOR3_B001_H
#define SOR3_B001_H

/* Batch 1: the unpackers and what they need. */
#include "sor3_game.h"

void sor3_nemesis_vdp(uint32_t src);                        /* $001452 */
void sor3_nemesis(uint32_t src, uint32_t dst);              /* $001464 */
void sor3_enigma(uint32_t src, uint32_t dst, uint16_t add); /* $001592 */
void sor3_queue_add(uint16_t list);                         /* $001710 */
void sor3_queue_start(void);                                /* $001776 */
void sor3_queue_send(void);                                 /* $0017CC */
uint32_t sor3_tiles_list(uint32_t list);                    /* $030E42 */
uint32_t sor3_maps_list(uint32_t list);                     /* $030E5C */
void sor3_vram_tile(uint16_t tile);                         /* $030F58 */
uint32_t sor3_vram_at(uint16_t vram);                       /* $030F5A */
void sor3_pad6_modes(uint32_t pad, uint32_t record);        /* $0004B4 */

void sor3_tile_sets(uint32_t sets);                         /* $00129A */
void sor3_logo_palette(void);                               /* $0008E4 */
void sor3_hblank(void);                                     /* $000B18 */
void sor3_vdp_registers(void);                              /* $000B42 */
void sor3_vscroll_zero(void);                               /* $000BDE */

#endif
