#ifndef SOR3_B014_H
#define SOR3_B014_H

/* Batch 14: pieces that many objects use. */
#include "sor3_game.h"

void sor3_hit_voice(uint32_t object);           /* $023A54 */
void sor3_foe_restart(uint32_t object);         /* $023B30 */
bool sor3_flash_busy(uint32_t object);          /* $024080 */
void sor3_object_box(uint32_t object);          /* $0242E6 */
bool sor3_frame_unlisted(uint32_t object);      /* $024C22 */
bool sor3_off_screen(uint32_t object);          /* $0253F8 */
bool sor3_player_kind3(uint32_t object);        /* $02554C */
bool sor3_kind_34(uint32_t object);             /* $0255B2 */
void sor3_foe_268f8(uint32_t object);           /* $0268F8 */
void sor3_part_follow(uint32_t object);         /* $0268FA */
bool sor3_scroll_push(uint32_t object);         /* $026CE8 */
void sor3_jp_part_follow(uint32_t object);      /* JP $02793A */
void sor3_foe_26dea(uint32_t object);           /* $026DEA */
bool sor3_other_away(void);                     /* $026E1C */
void sor3_foe_turn(uint32_t object);            /* $02757E */
void sor3_speed_up(uint32_t object);            /* $0279DA */
void sor3_blink_away(uint32_t object);          /* $027C4C */
void sor3_wait_away(uint32_t object);           /* $027D92 */
void sor3_part_throw(uint32_t object);          /* $0285DE */

/* The cold ones. */
void sor3_state2_25708(uint32_t object);        /* $025708 */
void sor3_jp_land_28290(uint32_t object);       /* JP $028290 */
void sor3_state2_276e6(uint32_t object);        /* $0276E6 */
void sor3_jp_enter_left(uint32_t object);       /* JP $02843E */
void sor3_jp_enter_right(uint32_t object);      /* JP $028450 */
void sor3_jp_enter_speed(uint32_t object, uint16_t entry); /* JP $028642 */
void sor3_jp_sway(uint32_t object);             /* JP $028CF0 */
bool sor3_jp_edge_speed(uint32_t object);       /* JP $028D5E */
void sor3_jp_part_drop(uint32_t object);        /* JP $029188 */
unsigned sor3_jp_part_hit(uint32_t object);     /* JP $0291C8 */
void sor3_jp_recoil(uint32_t object);           /* JP $02929A */

#endif
