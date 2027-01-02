#ifndef SOR3_B005_H
#define SOR3_B005_H

/* Batch 5: pieces of the player's states, of the scores between the stages and of the battle. */
#include "sor3_game.h"

void sor3_clear_bonus(void);                    /* $00538C */
void sor3_vram_go(uint16_t vram);               /* $005800, $0072EC, $0073BC */
void sor3_battle_5cb6(uint32_t object);         /* $005CB6 */
void sor3_battle_5cd4(uint32_t object);         /* $005CD4 */
void sor3_battle_5cf2(uint32_t object);         /* $005CF2 */
void sor3_battle_5d10(uint32_t object);         /* $005D10 */
void sor3_battle_5db8(uint32_t object);         /* $005DB8 */
void sor3_battle_5dc8(uint32_t object);         /* $005DC8 */
void sor3_battle_5dde(uint32_t object);         /* $005DDE */
void sor3_battle_reset(void);                   /* $006F26 */
uint8_t sor3_jp_random(void);                   /* JP $008268 */
uint32_t sor3_slot_7b48(void);                  /* $007B48 */
/* Both change only the low word of `pads`. */
uint32_t sor3_jp_pad_turn(uint32_t pads);       /* JP $008AB0 */
uint32_t sor3_pad_choice(uint32_t object, uint32_t pads); /* $007D32 */
void sor3_player_951c(uint32_t object);         /* $00951C */
void sor3_player_stand(uint32_t object);        /* $009BCC */
void sor3_player_free(uint32_t object);         /* $009C06 */
void sor3_player_c8d2(uint32_t object);         /* $00C8D2 */
uint32_t sor3_slot_cab0(void);                  /* $00CAB0: 0 if none is free */
void sor3_player_d8aa(uint32_t object);         /* $00D8AA */
void sor3_player_db38(uint32_t object);         /* $00DB38 */
void sor3_player_de6c(uint32_t object);         /* $00DE6C */
void sor3_scroll_follow(void);                  /* $00DF2E */
void sor3_stage_e07e(void);                     /* $00E07E */
void sor3_player_e080(uint32_t object);         /* $00E080 */
void sor3_player_e0d0(uint32_t object);         /* $00E0D0 */
uint32_t sor3_player_walk_off(uint32_t object, uint32_t pads); /* $00E3B0 */

#endif
