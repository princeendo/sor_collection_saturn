/* An empty sprite list, cells with a number added, and the mouse. */
#include "sor3_b002.h"

SOR3_COLD_CODE

/* @routine $000C2A
 * No sprite: the end mark in front, in work RAM and in the VDP's list. */
void sor3_sprites_none(void) {
    sor3_w32(0xFFF200, 0u);
    sor3_dev_write(SOR3_VDP_CTRL, 0x70000003u, 4u);
    sor3_dev_write(SOR3_VDP_DATA, 0u, 4u);
}

/* @routine $000C92
 * Rows of cells to a plane, with `add` added to each. `rows` and `columns` are less one. Returns
 * the address after the cells. */
uint32_t sor3_cells_add(uint32_t src, uint32_t command, uint16_t rows, uint16_t columns, uint16_t add) {
    const uint32_t n = columns + 1u;
    for (uint32_t row = 0u; row <= rows; row++, src += 2u * n, command += 0x800000u) {
        sor3_dev_write(SOR3_VDP_CTRL, command, 4u);
        const uint8_t *const cells = sor3_data(src, 2u * n);
        for (uint32_t i = 0u; i < n; i++) sor3_dev_write(SOR3_VDP_DATA, (uint16_t)(sor3_be16(cells + 2u * i) + add), 2u);
    }
    return src;
}

/* @routine $000F46
 * A pad by its handshake, if it says that it is of kind 4: each of its four answers waits for the
 * line that it answers on, and all four together have 256 tries. Keeps the 16 buttons held and
 * the new ones in `record`. `place` is 0 for the first port and 2 for the second. False: none there. */
bool sor3_pad_shake(uint32_t record, uint16_t place) {
    enum { LINE = 2 };
    const uint32_t port = 0xA10003u + (uint32_t)(int32_t)(int16_t)place;
    sor3_dev_write(port + 6u, 0x41u, 1u);
    sor3_dev_write(port, 0u, 1u);
    bool there = (sor3_dev_read(port, 1u) & 0x0Fu) == 4u;
    uint32_t up = 0u; /* the buttons, a 1 for one that is up */
    if (there) {
        sor3_w8(record, 3u);
        sor3_dev_write(port, 1u, 1u);
        uint32_t tries = 256u;
        for (uint32_t i = 0u; i < 4u && there; i++) {
            const uint32_t wanted = i % 2u == 0u ? LINE : 0u;
            while (there && (sor3_dev_read(port, 1u) & LINE) != wanted) there = --tries != 0u;
            if (!there) break;
            up = up << 4 | (sor3_dev_read(port, 1u) >> 2 & 0x0Fu);
            if (i < 3u) sor3_dev_write(port, i % 2u, 1u);
        }
    }
    sor3_dev_write(port, 0x40u, 1u);
    if (!there) return false;
    const uint32_t held = ~up & 0xFFFFu;
    const uint32_t before = sor3_r16(record + 2u);
    sor3_w16(record + 2u, (uint16_t)held);
    sor3_w16(record + 4u, (uint16_t)((held ^ before) & held));
    return true;
}
