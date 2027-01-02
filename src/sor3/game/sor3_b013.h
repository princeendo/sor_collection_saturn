#ifndef SOR3_B013_H
#define SOR3_B013_H

/* Batch 13: where a boss goes, and small questions and answers that all enemies use. */
#include "sor3_b012.h"

/* $021ABA: a place ($40, $44) as seen from an object: `seen` holds it in x and y. */
void sor3_look_place_21aba(uint32_t object, sor3_seen_t *seen);
uint32_t sor3_steer_21afa(uint32_t object);                             /* $021AFA: what it added to +$50 */
uint16_t sor3_way_round_21ca4(const sor3_seen_t *seen);                 /* $021CA4: 0 to 15 */
void sor3_rim_reached_21dd4(uint32_t object);                           /* $021DD4 */
void sor3_rim_left_21dee(uint32_t object);                              /* $021DEE */
void sor3_keep_in_view_21f20(uint32_t object);                          /* $021F20 */
void sor3_boss_come_back_21f4c(uint32_t object);                        /* $021F4C */
void sor3_sound_later_21fae(void);                                      /* $021FAE */
uint16_t sor3_parts_free_223cc(void);                                   /* $0223CC */
uint16_t sor3_foes_used_22438(void);                                    /* $022438 */
void sor3_foes_drop_2249a(void);                                        /* $02249A */
void sor3_face_way_slow(uint32_t object, uint16_t way);                 /* $022536, $022D4E */
bool sor3_face_apart_22554(uint32_t object, uint32_t other);            /* $022554 */
void sor3_face_other_22588(uint32_t object, uint32_t other);            /* $022588 */
void sor3_face_middle_225b4(uint32_t object);                           /* $0225B4 */
void sor3_aim_22a04(uint32_t object, uint16_t way, uint32_t x, uint32_t y, uint32_t bare[2]); /* $022A04 */
bool sor3_player2_gone_22a82(void);                                     /* $022A82 */
void sor3_let_go_22f30(uint32_t object);                                /* $022F30 */
uint16_t sor3_view_x_22f56(uint32_t object);                            /* $022F56: $80 at the left edge */
uint16_t sor3_random_word_22fc8(void);                                  /* $022FC8 */
bool sor3_out_of_view_22fe0(uint32_t object);                           /* $022FE0 */
void sor3_part_start_230e6(uint32_t object, uint32_t part, uint32_t side, uint32_t up); /* $0230E6 */
void sor3_part_frame_23120(uint32_t object, uint32_t part, uint16_t frame); /* $023120 */
void sor3_item_taken_23172(uint32_t object, uint16_t more, uint32_t item);  /* $023172 */
void sor3_poison_2319c(void);                                           /* $02319C */
void sor3_foe_freed_2323c(uint32_t object);                             /* $02323C */
void sor3_part_end_23328(uint32_t object);                              /* $023328 */

#endif
