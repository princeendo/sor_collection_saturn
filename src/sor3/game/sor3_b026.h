#ifndef SOR3_B026_H
#define SOR3_B026_H

/* Batch 26: points for a hit, the six-button pad, things that lie or break, states of a boss
 * whose picture comes in two halves, and pictures of Japan's opening. */
#include "sor3_game.h"

void sor3_jp_struck_113a6(uint32_t object);                             /* JP $0113A6 */
void sor3_points_struck_11302(uint32_t object);                         /* $011302 */
bool sor3_points_by_11318(uint32_t player);                             /* $011318: true if it is a player who gets points */
void sor3_points_add(uint32_t player, uint32_t points);                 /* $011890 */
void sor3_life_118a2(uint32_t player);                                  /* $0118A2 */
void sor3_pad_11938(uint32_t to, uint32_t pad);                         /* $011938 */
uint16_t sor3_pad_1199a(uint32_t player, uint16_t held);                /* $01199A */
void sor3_thing_11a04(uint32_t object);                                 /* $011A04 */
void sor3_thing_still_11c16(uint32_t object);                           /* $011C16 */
void sor3_thing_blink_11c44(uint32_t object);                           /* $011C44 */
void sor3_thing_start_11e48(uint32_t thing);                            /* $011E48 */
/* $01209C. $011F76 makes the upper half of `request` the fraction of a speed ($011FBA). */
unsigned sor3_thing_break_1209c(uint32_t object, uint32_t *request);
void sor3_piece_part_1221a(uint32_t object);                            /* $01221A */

void sor3_jp_colours_13c0a(void);                                       /* JP $013C0A */
void sor3_jp_picture_13f2e(void);                                       /* JP $013F2E */
void sor3_jp_picture_13f84(void);                                       /* JP $013F84 */
void sor3_jp_picture_13fbc(void);                                       /* JP $013FBC */
void sor3_jp_picture_13fda(void);                                       /* JP $013FDA */
void sor3_jp_picture_13ff4(void);                                       /* JP $013FF4 */
void sor3_jp_picture_13ffe(void);                                       /* JP $013FFE */
void sor3_jp_picture_1402e(void);                                       /* JP $01402E */
void sor3_jp_picture_14038(void);                                       /* JP $014038 */
void sor3_jp_picture_1407a(void);                                       /* JP $01407A */
void sor3_jp_picture_14084(void);                                       /* JP $014084 */
void sor3_jp_picture_14140(void);                                       /* JP $014140 */
void sor3_jp_objects_144a0(void);                                       /* JP $0144A0 */

void sor3_sound_13bb8(void);                                            /* $013BB8 */
uint32_t sor3_cells_13c88(uint32_t list, uint16_t add);                 /* $013C88: the address after its part of the list */
void sor3_colours_13e68(void);                                          /* $013E68 */

void sor3_foe_1521c(uint32_t object);                                   /* $01521C */
void sor3_foe_154b4(uint32_t object);                                   /* $0154B4 */
void sor3_foe_1551e(uint32_t object);                                   /* $01551E */
void sor3_foe_15536(uint32_t object);                                   /* $015536 */
void sor3_foe_1574e(uint32_t object);                                   /* $01574E */
void sor3_foe_15a8a(uint32_t object);                                   /* $015A8A */

#endif
