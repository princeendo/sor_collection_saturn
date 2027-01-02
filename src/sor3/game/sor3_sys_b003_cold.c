/* The logo's colours, a new game's values, and which level comes next. */
#include "sor3_b003.h"

SOR3_COLD_CODE

SOR3_ADDR_ALL(k_shine, 0x23A3B0);

/* @routine $0021E6
 * The logo's colours one step on, every fourth frame. True: that was the last step. */
bool sor3_logo_shine(void) {
    const uint16_t tick = (uint16_t)(sor3_r16(0xFFF602) + 1u);
    sor3_w16(0xFFF602, tick);
    if ((tick & 3u) == 0u) sor3_w16(0xFFF600, (uint16_t)(sor3_r16(0xFFF600) - 2u));
    sor3_w8(0xFFF500, 1u);
    const uint16_t step = sor3_r16(0xFFF600);
    const uint8_t *const from = sor3_data(k_shine + (uint32_t)(int16_t)step, 22u);
    for (uint32_t i = 0u; i < 22u; i += 2u) sor3_w16(0xFFFA04 + i, sor3_be16(from + i));
    return step == 0u;
}

enum { PART = 0xFFFB02, LEVEL = 0xFFFB04, MODE = 0xFFFB00, FINISHED = 0xFFFB09 };

SOR3_VALUE(uint32_t, k_count, 0xFFFF30, 0xFFFF2C, 0xFFFF30);

/* @routine $00231E
 * @routine JP $0032CE
 * What a new game begins with. */
void sor3_game_reset(void) {
    sor3_w8(0xFF88E0, 0u);
    sor3_w8(0xFF88E1, 0u);
    sor3_w8(0xFF88E3, 0u);
    sor3_w16(0xFF88E8, 2u);
    sor3_w16(0xFF88EC, 0u);
    sor3_w8(0xFF88EE, 0u);
    sor3_w8(0xFF88F1, 0u);
    sor3_w8(0xFF88F2, 0u);
    if (sor3_edition != SOR3_JP) {
        sor3_w8(0xFF88EF, 0u);
        sor3_w8(0xFF88F0, 0u);
    }
    sor3_w8(0xFFFB08, 0u);
    sor3_w16(PART, 0u);
    sor3_w16(LEVEL, 0u);
    sor3_w8(FINISHED, 0u);
    sor3_w8(0xFFFB10, 0u);
    sor3_w8(0xFFFB11, 0u);
    sor3_w8(0xFFFB0C, 0u);
    sor3_w8(0xFFFB0D, 0u);
    for (uint32_t at = 0xFFFF1C; at <= 0xFFFF21; at++) sor3_w8(at, 0u);
    sor3_w16(SOR3_ED(k_count), 0u);
}

/* Per level: the scene after it, its last part (bytes); for level 4 six bytes for each way, the
 * parts in their order; for level 5 the next part by what was reached before. */
SOR3_ADDR(k_scenes, 0x0028CE, 0x00383E, 0x0028CE);
SOR3_ADDR(k_last_parts, 0x0028DE, 0x00384E, 0x0028DE);
SOR3_ADDR(k_ways, 0x002996, 0x003906, 0x002996);
SOR3_ADDR(k_ends, 0x0029B4, 0x003924, 0x0029B4);

/* @routine $0028A0
 * After a part of a level: the next part, the scene after the level's last one, or after that
 * scene the next level. */
void sor3_level_next(void) {
    const uint32_t finished = sor3_r8(FINISHED);
    const uint32_t level = sor3_r16(LEVEL);
    sor3_w8(FINISHED, finished & 0x7Fu);
    if ((finished & 0x80u) != 0u) {
        uint32_t next = (level + 1u) & 0xFFFFu;
        if (next == 6u && sor3_r8(0xFF88F1) == 0u) next = 7u;
        sor3_w16(LEVEL, (uint16_t)next);
        sor3_w16(PART, next >= 6u ? 1u : 0u);
        sor3_w16(MODE, 0x28u);
        return;
    }
    const uint32_t part = sor3_r8(PART + 1u);
    if (*sor3_data(SOR3_ED(k_last_parts) + (uint32_t)(int32_t)(int16_t)level, 1u) < part) {
        sor3_w16(MODE, 0x2Cu);
        sor3_w16(0xFF88EC, sor3_be16(sor3_data(SOR3_ED(k_scenes) + (uint32_t)(int32_t)(int16_t)(uint16_t)(2u * level), 2u)));
        sor3_w8(FINISHED, (uint8_t)(finished | 0x80u));
        return;
    }
    if (level == 4u) {
        if (part == 7u) {
            sor3_w8(FINISHED, (uint8_t)(finished | 0x80u));
            return;
        }
        uint32_t at = SOR3_ED(k_ways) + 6u * sor3_r8(0xFFFB08);
        while (*sor3_data(at++, 1u) != part) { }
        sor3_w8(PART + 1u, *sor3_data(at, 1u));
    } else if (level == 5u) {
        const uint32_t ending = sor3_r8(0xFF88E3);
        if (ending == 9u) {
            sor3_w16(PART, 7u);
        } else {
            const uint32_t been = sor3_r8(0xFFFF1C);
            sor3_w8(0xFFFF1C, (uint8_t)(been ^ 1u));
            if ((been & 1u) != 0u) sor3_w16(PART, 0u);
            else sor3_w8(PART + 1u, *sor3_data(SOR3_ED(k_ends) + ending, 1u));
        }
    } else {
        sor3_w16(PART, (uint16_t)(sor3_r16(PART) + 1u));
    }
    sor3_w16(MODE, 0x0Cu);
}
