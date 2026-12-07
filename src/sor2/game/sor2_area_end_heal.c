/*
 * An area's end that heals the players (M2.2c, Stage 8).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER_STRIDE = 0x100u,
    OBJ_HEALTH = 0x80u, /* word */
    OBJ_LIVES = 0x82u,  /* word: below 0 when out */
    HEAL = 0x20u,
    HEALTH_MAX = 0x68u,
};

/*
 * @routine $00839E
 *
 * An area's end handler (from $0081B2): each player ($FFEF00, then
 * $FFF000) with lives +$82 not below 0 whose life is kept ($0083E8,
 * which may spend one) gains $20 health +$80, at most $68 (an unsigned
 * compare). $008188 reads no register it leaves.
 */
void sor2_area_end_heal(void) {
    for (unsigned i = 0; i < 2u; i++) {
        const uint32_t self = PLAYER1 + i * PLAYER_STRIDE;
        if ((sor2_r16(self + OBJ_LIVES) & 0x8000u) != 0u) continue;
        if (sor2_end_life(self) != SOR2_LIFE_KEPT) continue;
        const uint16_t health = (uint16_t)(sor2_r16(self + OBJ_HEALTH) + HEAL);
        sor2_w16(self + OBJ_HEALTH, health);
        if (health > HEALTH_MAX) sor2_w16(self + OBJ_HEALTH, HEALTH_MAX);
    }
}
