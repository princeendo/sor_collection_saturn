#ifndef SOR3_B003_H
#define SOR3_B003_H

/* Batch 3: an object's animation, shadow and mark, the floor's push, and the next level. */
#include "sor3_game.h"

void sor3_animate(uint32_t object);                   /* $001C44 */
void sor3_shadow(uint32_t object);                    /* $00200A */
void sor3_mark(uint32_t object, uint16_t below);      /* $0020E4 */
bool sor3_logo_shine(void);                           /* $0021E6 */
void sor3_game_reset(void);                           /* $00231E */
bool sor3_pause_asked(uint32_t pad_new, uint32_t player); /* $002686 */
void sor3_push_players(void);                         /* $002698 */
void sor3_floor_edge(uint32_t object);                /* $002752 */
void sor3_level_next(void);                           /* $0028A0 */
uint32_t sor3_first_player(uint32_t players);         /* $002DCE */

#endif
