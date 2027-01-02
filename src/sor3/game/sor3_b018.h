#ifndef SOR3_B018_H
#define SOR3_B018_H

/* Batch 18: pieces of the stages: things that stand there, colours that change, lines. */
#include "sor3_game.h"

/* What the things of this batch have in common; no routine of its own in the original. */
void sor3_thing_base(uint32_t object, uint16_t tile, uint16_t kind, uint8_t flags);
void sor3_thing_at(uint32_t object, uint16_t x, uint16_t y);

void sor3_thing_35996(uint32_t object);                     /* $035996 */
void sor3_cells_36044(uint32_t at, uint32_t cells);         /* $036044 */
void sor3_colours_36640(void);                              /* $036640 */
void sor3_colours_3669e(void);                              /* $03669E */
void sor3_colours_3676c(void);                              /* $03676C */
void sor3_colours_368e6(void);                              /* $0368E6 */
void sor3_colours_36958(void);                              /* $036958 */
void sor3_lines_clear(void);                                /* $036D4C */
void sor3_lines_apart(void);                                /* $036E8E */
void sor3_thing_37018(uint32_t object);                     /* $037018 */
void sor3_thing_3706e(uint32_t object);                     /* $03706E */
void sor3_colours_38146(void);                              /* $038146 */
void sor3_colours_381a2(void);                              /* $0381A2 */
void sor3_thing_3845e(uint32_t object);                     /* $03845E */
void sor3_thing_385fe(uint32_t object);                     /* $0385FE */
void sor3_thing_3879e(uint32_t object);                     /* $03879E */
void sor3_thing_shown(uint32_t object);                     /* $03896C */
void sor3_thing_38a34(uint32_t object);                     /* $038A34 */
void sor3_thing_38aa8(uint32_t object);                     /* $038AA8 */
void sor3_colours_394ce(void);                              /* $0394CE */
void sor3_thing_leave(uint32_t object, uint32_t speed);     /* $0395C8 */
void sor3_lines_add(uint32_t at, uint16_t add);             /* $03A30C */
void sor3_planes_sway(void);                                /* $03A31C */
void sor3_thing_3a3a6(uint32_t object);                     /* $03A3A6 */
void sor3_thing_3a44a(uint32_t object);                     /* $03A44A */
void sor3_thing_3a4d0(uint32_t object);                     /* $03A4D0 */
void sor3_thing_3a556(uint32_t object);                     /* $03A556 */

#endif
