/*
 * Touch tests between objects (M2.2b).
 */
#include "sor2_game.h"

enum {
    OBJ_DEPTH = 0x24u,      /* the depth (Y) position */
    OBJ_HALF_DEPTH = 0x6Au, /* half the object's depth */
};

/*
 * @routine $0053EA
 *
 * Do objects a (A2) and b (A3) overlap in depth? With
 *   d = (a.depth + a.half) - (b.depth - b.half)   (16 bits)
 * true (the original's C set) when d is not negative and, as a signed
 * word, at most 2 * (a.half + b.half). Its callers ($004B18 and four
 * others) test C; the data registers it leaves (D0-D3) are not returned.
 */
bool sor2_depth_overlap(uint32_t a, uint32_t b) {
    const uint16_t a_half = sor2_r16(a + OBJ_HALF_DEPTH);
    const uint16_t top = (uint16_t)(a_half + sor2_r16(a + OBJ_DEPTH));
    const uint16_t b_half = sor2_r16(b + OBJ_HALF_DEPTH);
    const uint16_t bottom = (uint16_t)(sor2_r16(b + OBJ_DEPTH) - b_half);
    const uint16_t d = (uint16_t)(top - bottom);
    if ((d & 0x8000u) != 0u) {
        return false;
    }
    const uint16_t limit = (uint16_t)((uint16_t)(b_half * 2u) + (uint16_t)(a_half * 2u));
    return (int16_t)d <= (int16_t)limit;
}
