/*
 * The controller reads in the VBlank handler, with the Z80 off the bus
 * (M2.2b). Every port access goes through sor2_dev_read and
 * sor2_dev_write in the original's order and sizes.
 *
 * A pad is two bytes: the buttons held, then those newly pressed (bit 7
 * Start, 6 A, 5 C, 4 B, 3 right, 2 left, 1 down, 0 up).
 */
#include "sor2_game.h"

enum {
    PAD1 = 0xFFFFFC08u,      /* pad 1 (held, pressed); pad 2 at $FC0A */
    PAD2 = 0xFFFFFC0Au,
    PAD_SAME = 0xFFFFFC6Du,  /* byte: $FF when the last pad read gave equal halves */
    PORT1 = 0xA10003u,       /* pad data ports (bit 6: TH) */
    PORT2 = 0xA10005u,
    Z80_BUSREQ = 0xA11100u,  /* word $100: request the bus, 0: release; bit 0 read: not granted yet */
};

/* MOVE.W #$100,$A11100 and the BTST #0 loop on its byte until granted. */
static void z80_bus_take(void) {
    sor2_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUSREQ, 1u) & 0x01u) != 0u) {
    }
}

static void z80_bus_release(void) { sor2_dev_write(Z80_BUSREQ, 0x0000u, 2u); }

/*
 * @routine $0019DC
 *
 * Read the three-button pad at `port` (A6) into the two bytes at `pad`
 * (A5): TH low (byte 0 to the port), read Start and A (bits 5 and 4 of
 * that byte, to bits 7 and 6), TH high (byte $40), read up, down, left,
 * right, B and C (bits 0-5). The held byte is the inverse of those eight;
 * the pressed byte is held & (held ^ the held byte before). $FFFC6D is
 * $FF when the second read's six bits equal the whole first read, else 0.
 * Its caller ($0019CC) reads A5 + 2 (the next pad) and A6, which it keeps;
 * no other register.
 */
void sor2_read_pad(uint32_t port, uint32_t pad) {
    sor2_dev_write(port, 0x00u, 1u);
    const uint8_t low = (uint8_t)sor2_dev_read(port, 1u);
    sor2_dev_write(port, 0x40u, 1u);
    const uint8_t high = (uint8_t)(sor2_dev_read(port, 1u) & 0x3Fu);
    const uint8_t held = (uint8_t)~((uint8_t)((uint8_t)(low << 2) & 0xC0u) | high);
    const uint8_t before = sor2_r8(pad);
    sor2_w8(pad, held);
    sor2_w8(pad + 1u, (uint8_t)((before ^ held) & held));
    sor2_w8(PAD_SAME, high == low ? 0xFFu : 0x00u);
}

/*
 * @routine $0019CC
 *
 * Read pad 1 ($A10003) into $FFFC08 and pad 2 ($A10005) into $FFFC0A
 * ($0019DC twice, the second time fallen into). Its caller ($0019AE)
 * reads no register it leaves.
 */
void sor2_read_pads(void) {
    sor2_read_pad(PORT1, PAD1);
    sor2_read_pad(PORT2, PAD2);
}

/*
 * @routine $0019AE
 *
 * Read both pads ($0019CC) with the Z80 off the bus: request it, wait for
 * the grant, read, release. Its caller (the VBlank handler at $0004AA)
 * reads no register it leaves.
 */
void sor2_read_pads_z80_off(void) {
    z80_bus_take();
    sor2_read_pads();
    z80_bus_release();
}
