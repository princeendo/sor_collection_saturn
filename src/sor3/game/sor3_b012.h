#ifndef SOR3_B012_H
#define SOR3_B012_H

/* Batch 12: a fighter of the lone kind ($01FE3C), what bosses look at, and two transfers. */
#include "sor3_game.h"

/* Another object as seen from one: what a search that finds nobody does not reach stays. */
typedef struct {
    uint32_t who;
    uint16_t apart; /* both distances together; if nobody is there, the state it was in */
    uint16_t way;   /* bit 0: it is to the right, 1: nearer, 2: they look different ways; 15: nobody */
    uint16_t x, y;  /* distances */
} sor3_seen_t;

void sor3_foes_end_1fdea(uint32_t object);                              /* $01FDEA */
void sor3_foe_strength_1ff44(uint32_t object);                          /* $01FF44 */
void sor3_foe_face_way_2010c(uint32_t object);                          /* $02010C */
/* $020150: how many callers to leave. */
unsigned sor3_foe_arrived_20150(uint32_t object, uint32_t x, uint32_t y);
void sor3_foe_again_2045e(uint32_t object);                             /* $02045E */
void sor3_foe_face_2068c(uint32_t object, uint32_t other);              /* $02068C */
void sor3_foe_grab_20948(uint32_t object, uint32_t other);              /* $020948 */
void sor3_foe_gone_20c1c(uint32_t object);                              /* $020C1C */
void sor3_foe_leap_20ede(uint32_t object);                              /* $020EDE */
bool sor3_foe_near_2103a(uint32_t object, uint16_t x, uint16_t y, uint16_t *way); /* $02103A */
void sor3_foe_2105a(uint32_t object);                                   /* $02105A */
uint32_t sor3_slot_2105c(void);                                         /* $02105C: a free slot, or 0 */
void sor3_face_target_210bc(uint32_t object);                           /* $0210BC */
void sor3_face_way_210f2(uint32_t object, uint16_t way);                /* $0210F2 */
bool sor3_fade_21330(uint32_t goal, uint32_t colours, uint8_t wait);    /* $021330: true when done */
int32_t sor3_speed_quarters_213da(int32_t speed, uint16_t less_one);    /* $0213DA */
void sor3_strip_send_214c4(void);                                       /* $0214C4 */
void sor3_strip_next_214fc(void);                                       /* $0214FC */
void sor3_object_end_21572(uint32_t object);                            /* $021572 */
/* $02158C: true if `y` is off the floor; the last border it was held against. */
bool sor3_off_floor_2158c(uint16_t y, uint16_t *border);
void sor3_hit_wall_2162c(uint32_t object);                              /* $02162C */
void sor3_burst_218e8(uint32_t object);                                 /* $0218E8 */
void sor3_cells_send_2199c(void);                                       /* $02199C */
bool sor3_target_219f4(uint32_t object, sor3_seen_t *seen);             /* $0219F4: false if nobody */
bool sor3_look_21a64(uint32_t object, uint32_t other, sor3_seen_t *seen); /* $021A64: the same */

#endif
