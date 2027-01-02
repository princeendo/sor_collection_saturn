/* The conditions of the enemy lists, and what a level's start does to players and enemies. */
#include "sor3_b021.h"

enum { STAGE_WAY = 0xFF8815 };

/* @routine $04930C
 * Wait until the camera is at $450; then the stage goes on in way 1. */
bool sor3_list_wait_04930C(void) {
    if (sor3_r16(0xFFF710) < 0x450u) return true;
    sor3_w8(STAGE_WAY, 1u);
    return false;
}

/* @routine $049310
 * Wait for the sign at $FF8816; then the stage goes on in way 2. */
bool sor3_list_wait_049310(void) {
    if (sor3_r8(0xFF8816) == 0u) return true;
    sor3_w8(STAGE_WAY, 2u);
    return false;
}

/* @routine $049318
 * Wait until the camera stands still and the stage says so at $FF881E. */
bool sor3_list_wait_049318(void) { return sor3_r8(0xFFF60D) != 0u || sor3_r8(0xFF881E) == 0u; }

enum { HEALTH_FULL = 0x34 };

/* @routine $0495BA
 * A health of more than one full bar becomes lives and what is left over; the maximum too. */
void sor3_health_lives_0495BA(uint32_t player) {
    uint32_t health = sor3_r8(player + 0x6Cu);
    while (health > HEALTH_FULL) {
        health -= HEALTH_FULL;
        sor3_w16(player + 0x8Au, (uint16_t)(sor3_r16(player + 0x8Au) + 1u));
    }
    sor3_w8(player + 0x6Cu, (uint8_t)health);
    sor3_w8(player + 0x6Du, (uint8_t)health);
}

/* @routine $04997C
 * Was this entry of an enemy list done before? Its word at 8 is the place of its mark. */
bool sor3_list_done_04997C(uint32_t entry) {
    const uint32_t mark = sor3_be16(sor3_data(entry + 8u, 2u));
    return sor3_r8(0xFFF5A0u + (uint32_t)(int32_t)(int16_t)(uint16_t)mark) != 0u;
}

/* @routine $049A16
 * No enemy is left, and no list runs. */
void sor3_foes_clear_049A16(void) {
    for (uint32_t foe = 0xFFE100; foe < 0xFFE700; foe += 0x100u) {
        if (sor3_r16(foe) == 0u) continue;
        sor3_w16(foe, 0u);
        sor3_w8(foe + 0x1Eu, 0u);
        sor3_w16(foe + 0x0Cu, 0u);
        sor3_w8(foe + 0x1Fu, 0u);
        sor3_w16(foe + 0x5Eu, 0u);
        sor3_w16(foe + 0x60u, 0u);
        sor3_w8(foe + 0x58u, 0u);
    }
    sor3_w8(0xFFF55A, 0u);
    sor3_w16(0xFFF550, 0xFFFFu);
}
