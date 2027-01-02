#ifndef SOR3_B015_H
#define SOR3_B015_H

/* Batch 15: states of several kinds of enemy, and what they throw and leave behind. */
#include "sor3_b013.h"

/* $028D5C: false if the other cannot be fought now; x and y then stay as they were. */
bool sor3_look_fighter_28d5c(uint32_t object, uint32_t other, sor3_seen_t *seen);
unsigned sor3_foe_throws_28ec8(uint32_t object);                        /* $028EC8: callers to leave */
bool sor3_target_down_28f4a(uint32_t object);                           /* $028F4A */
void sor3_foe_29000(uint32_t object);                                   /* $029000 */
void sor3_slot_free_29922(uint32_t object);                             /* $029922, $02DC76 */
void sor3_part_29a40(uint32_t object);                                  /* $029A40 */
void sor3_part_29a42(uint32_t object);                                  /* $029A42 */
void sor3_part_29a6c(uint32_t object);                                  /* $029A6C */
void sor3_part_29a96(uint32_t object);                                  /* $029A96 */
void sor3_foe_up_2a2fa(uint32_t object);                                /* $02A2FA */
void sor3_shadow_start_2c148(uint32_t object, uint32_t shadow);         /* $02C148 */
void sor3_foe_turned_2ca4a(uint32_t object);                            /* $02CA4A, $02DB46 */
void sor3_shadow_follow_2ce60(uint32_t object);                         /* $02CE60 */
void sor3_foe_seen_again_2cfaa(uint32_t object);                        /* $02CFAA */
void sor3_foe_falls_2d07e(uint32_t object);                             /* $02D07E */
void sor3_foe_lies_2d0be(uint32_t object);                              /* $02D0BE */
void sor3_foe_fades_2d0ee(uint32_t object);                             /* $02D0EE */
void sor3_foe_start_2d3f4(uint32_t object);                             /* $02D3F4 */
void sor3_foe_2d894(uint32_t object);                                   /* $02D894 */
bool sor3_back_to_it_2f164(uint32_t object, uint32_t other);            /* $02F164 */
void sor3_face_way_2f1ae(uint32_t object, uint16_t way);                /* $02F1AE, $02FBC4 */
uint8_t sor3_own_random_2f1c0(uint32_t object);                         /* $02F1C0, $02FBD6 */
void sor3_foe_hover_2fafc(uint32_t object);                             /* $02FAFC */

#endif
