/*
 * SoR2 native game logic: an enemy's cry (its voice sample by kind).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_KIND = 0x0Cu,
    CRY_TABLE = 0x00EB0Eu,    /* by kind (+1 for the second): the voice byte, 0 for none */
    CRY_VOICE = 0xFFFFFC4Cu,  /* byte: the voice the request plays */
    SOUND_CRY = 0x0426u,
};

/* The original's tail at $00EAF4: the byte at CRY_TABLE + `at`. */
static void cry_at(uint16_t at) {
    const uint8_t voice = *sor2_data(CRY_TABLE + (uint32_t)(int32_t)(int16_t)at, 1u);
    if (voice == 0u) return;
    sor2_w8(CRY_VOICE, voice);
    sor2_sound_request(SOUND_CRY);
}

/*
 * @routine $00EADE
 *
 * The cry of `self` (A2) as it is knocked down: the byte at $EB0E + kind
 * (+$0C); when nonzero it goes to $FFFC4C and sound $0426 is requested.
 * Its callers read no register it leaves (D0, D1, A0).
 */
void sor2_enemy_cry(uint32_t self) { cry_at(sor2_r16(self + OBJ_KIND)); }

/*
 * @routine $00EAEA
 *
 * As $00EADE with the byte after it ($EB0F + kind): the cry as `self` (A2)
 * is defeated. Its callers read no register it leaves.
 */
void sor2_enemy_cry2(uint32_t self) { cry_at((uint16_t)(sor2_r16(self + OBJ_KIND) + 1u)); }
