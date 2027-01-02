/* The pads' ports at the start, and cells that lists in the cartridge describe. */
#include "sor3_b001.h"
#include "sor3_b002.h"
#include "sor3_b004.h"
#include "sor3_b023.h"

SOR3_COLD_CODE

/* @routine $000900
 * Cells to a plane as a list says it: the VDP's command, columns and rows less one, then the
 * cells, each to have the priority bit. Returns the address after them. */
uint32_t sor3_cells_listed_000900(uint32_t list) {
    const uint8_t *const head = sor3_data(list, 8u);
    return sor3_cells_add(list + 8u, sor3_be32(head), sor3_be16(head + 6), sor3_be16(head + 4), 0x8000u);
}

/* @routine JP $001DCE
 * The three ports' select lines are ours and high, then the VDP's registers. */
void sor3_jp_ports_001dce(void) {
    for (uint32_t port = 0xA10009u; port <= 0xA1000Du; port += 2u) sor3_dev_write(port, 0x40u, 1u);
    sor3_dev_write(0xA10003u, 0xC0u, 1u);
    sor3_vdp_registers();
}

/* @routine $000CDC
 * Which pads have six buttons ($FFFF34, $FFFF35: $FF if so), asked twice. The original waits a
 * little before each time. */
void sor3_pads_find_000cdc(void) {
    sor3_dev_write(0xA11100u, 0x0100u, 2u);
    while ((sor3_dev_read(0xA11100u, 1u) & 1u) != 0u) { }
    for (uint32_t port = 0xA10009u; port <= 0xA1000Du; port += 2u) sor3_dev_write(port, 0x40u, 1u);
    for (uint32_t port = 0xA10003u; port <= 0xA10007u; port += 2u) sor3_dev_write(port, 0x40u, 1u);
    for (uint32_t port = 0xA10013u; port <= 0xA1001Fu; port += 6u) sor3_dev_write(port, 0u, 1u);
    for (uint32_t time = 0u; time < 2u; time++) {
        sor3_w8(0xFFFF24, 0u);
        sor3_w8(0xFFFF34, sor3_pad_shake(0xFFFF24u, 0u) ? 0xFFu : 0u);
        sor3_w8(0xFFFF2A, 0u);
        sor3_w8(0xFFFF35, sor3_pad_shake(0xFFFF2Au, 2u) ? 0xFFu : 0u);
    }
    sor3_dev_write(0xA11100u, 0u, 2u);
}

/* For each of the maps from 1 on: its cells, the VDP's command, columns and rows less one. */
SOR3_ADDR(k_maps_0011c8, 0x0011F2, 0x00223C, 0x0011F2);

/* @routine $0011C8
 * Up to four maps to the planes, by their numbers: a byte each from the lowest on, 0 for none. */
void sor3_maps_0011c8(uint32_t ids) {
    for (; ids != 0u; ids >>= 8) {
        const uint32_t id = ids & 0xFFu;
        if (id == 0u) continue;
        const uint8_t *const map = sor3_data(SOR3_ED(k_maps_0011c8) + 12u * (id - 1u), 12u);
        (void)sor3_cells_rows(sor3_be32(map), sor3_be32(map + 4), sor3_be16(map + 10), sor3_be16(map + 8));
    }
}

/* Eight bytes for each letter. */
SOR3_ADDR(k_letters_004c4e, 0x004B1E, 0x005A0C, 0x004B1E);

/* @routine $004C4E
 * The same as $004C10 for the letters of another line, which has no $0C to $14. */
void sor3_letter_004c4e(uint32_t object) {
    enum { WAIT = 0xFFF662 };
    if (sor3_r16(0xFFF72A) != 0u) {
        sor3_w16(WAIT, 660u);
        return;
    }
    const uint16_t left = (uint16_t)(sor3_r16(WAIT) - 1u);
    sor3_w16(WAIT, left);
    if ((left & 0x8000u) == 0u) return;
    sor3_w16(object, 0x0Cu);
    uint16_t letter = sor3_r16(object + 0x0Eu);
    if (letter >= 0x16u) letter = (uint16_t)(letter - 10u);
    (void)sor3_letter_start(object, SOR3_ED(k_letters_004c4e) + (uint16_t)(letter << 3));
}
