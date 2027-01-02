#ifndef SOR3_B007_H
#define SOR3_B007_H

/* Batch 7: edges of the ground, what lies and is carried, and Japan's own player states. */
#include "sor3_game.h"

/* `line` is an edge's 8 bytes; the next edge is the next 8. */
bool sor3_edge_10ff0(uint32_t object, uint32_t line, uint16_t ends[2]); /* $010FF0; ends: if true, left and right */
/* Returns how many callers to leave. With 1 the one who goes on gets true, and his D5 bit 1. */
unsigned sor3_edge_110a6(uint32_t line, uint16_t x, uint16_t y);        /* $0110A6 */
void sor3_behind_11218(uint32_t object);                                /* $011218 */
void sor3_slots_11650(void);                                            /* $011650 */
/* -1 when they are not near; else 0 or more. */
int32_t sor3_near_118f6(uint32_t object, uint32_t other);               /* $0118F6 */
void sor3_buttons_11948(uint32_t to, uint32_t from);                    /* $011948 */
uint8_t sor3_buttons_119ba(uint32_t from);                              /* $0119BA */
void sor3_thing_free_11dea(uint32_t object);                            /* $011DEA */
void sor3_thing_11dfc(uint32_t object);                                 /* $011DFC */
void sor3_drop_11dfe(uint32_t object);                                  /* $011DFE */
void sor3_thing_start_11e8a(uint32_t object);                           /* $011E8A */
void sor3_bounce_12014(uint32_t object);                                /* $012014 */
void sor3_jp_still_11d5a(uint32_t object);                              /* JP $011D5A */

void sor3_jp_overlay_10bca(uint32_t object);                            /* JP $010BCA */
void sor3_jp_state_10cee(uint32_t object);                              /* JP $010CEE */
void sor3_jp_state_10e42(uint32_t object);                              /* JP $010E42 */
/* The other's depth less the object's: only its sign, and whether it is 0. */
int32_t sor3_jp_depth_1150a(uint32_t object, uint32_t other);           /* JP $01150A */

#endif
