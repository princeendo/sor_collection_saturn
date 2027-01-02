#ifndef SOR3_B023_H
#define SOR3_B023_H

/* Batch 23: the pads of the USA and Europe, fills and copies, the pause, a stage's way out, and
 * who gets the points for a foe. */
#include "sor3_game.h"

void sor3_pads6_0004a2(void);                                           /* $0004A2 */
/* `record`: what a pad of six has, `demo`: where a demo's place is, `gone`: cleared without a pad. */
void sor3_pad_read_000dde(uint32_t pad, uint32_t record, uint32_t demo, uint32_t gone, uint16_t place);
void sor3_pads_find_000cdc(void);                                       /* $000CDC */
void sor3_jp_ports_001dce(void);                                        /* JP $001DCE */
uint32_t sor3_cells_listed_000900(uint32_t list);                       /* $000900 */
void sor3_fill32_001072(uint32_t to, uint32_t value);                   /* $001072 */
/* `bytes`: 128 for $001084, 64 for Japan's $0020EE. */
void sor3_vdp_fill_001084(uint32_t value, uint32_t bytes);
void sor3_copy56_0010ea(uint32_t src, uint32_t dst);                    /* $0010EA */
void sor3_vdp_copy128_001108(uint32_t src);                             /* $001108 */
uint32_t sor3_colours_next_00117a(uint32_t src);                        /* $00117A */
void sor3_maps_0011c8(uint32_t ids);                                    /* $0011C8 */
void sor3_pause_002638(void);                                           /* $002638 */
void sor3_floor_edges_002706(void);                                     /* $002706 */
/* `six`: the player has a pad of six buttons, whose word is `pad6`; `pad`: the other's byte. */
void sor3_way_out_002a82(uint32_t player, uint32_t list, bool six, uint16_t pad6, uint8_t pad);
void sor3_foe_points_0043c4(uint32_t object);                           /* $0043C4 */
int32_t sor3_wave_004526(uint16_t angle);                               /* $004526 */
void sor3_letter_004c10(uint32_t object);                               /* $004C10 */
void sor3_letter_004c4e(uint32_t object);                               /* $004C4E */
void sor3_bonus_all_0050b2(void);                                       /* $0050B2 */

#endif /* SOR3_B023_H */
