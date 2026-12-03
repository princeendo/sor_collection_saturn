/* Bus-level timing of the Mega Drive system model (synthetic data only). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "md_bus.h"
#include "../../tools/host_ref/sor2_lifted_seed/native.h"

static uint8_t g_wram[MD_WRAM_SIZE];
static uint8_t g_vram[MD_VRAM_SIZE];
static uint8_t g_rom[0x400];

/*
 * Eight VRAM words through the data port at one instant during active
 * display. Returns the time the 68000 lost to the VDP's write FIFO.
 */
static uint64_t fifo_burst(m68k_timing_t mode) {
    md_system_t *sys = calloc(1, sizeof(*sys));
    assert(sys != NULL);
    memset(g_vram, 0, sizeof(g_vram));
    md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
    md_system_set_timing(sys, mode);
    m68k_bus_t *bus = &sys->cpu.bus;
    bus->write16(bus->bus_ctx, 0xC00004u, 0x8144u); /* display on */
    bus->write16(bus->bus_ctx, 0xC00004u, 0x8F02u); /* step 2 */
    bus->write16(bus->bus_ctx, 0xC00004u, 0x5000u); /* VRAM write at $1000 */
    bus->write16(bus->bus_ctx, 0xC00004u, 0x0000u);
    /* As in a visible line: the display on, the line starting before now. */
    sys->vdp.in_vblank = false;
    const int32_t mclk = (int32_t)(sys->cpu.cycles - sys->cycle_base) * 7 + sys->mclk_base;
    sys->line_mclk0 = mclk / 3420 * 3420;
    const uint64_t t0 = m68k_now(&sys->cpu);
    for (unsigned i = 0u; i < 8u; i++) {
        bus->write16(bus->bus_ctx, 0xC00000u, (uint16_t)(0x1101u * (i + 1u)));
    }
    const uint64_t lost = m68k_now(&sys->cpu) - t0;
    /* The words are stored in order whatever the timing. */
    for (unsigned i = 0u; i < 8u; i++) {
        const uint16_t w = (uint16_t)(0x1101u * (i + 1u));
        assert(g_vram[0x1000u + 2u * i] == (uint8_t)(w >> 8));
        assert(g_vram[0x1001u + 2u * i] == (uint8_t)w);
    }
    assert(sys->vdp.addr == 0x1010u);
    free(sys);
    return lost;
}

/*
 * Exact timing models the FIFO: with four entries pending the 68000 waits
 * for an access slot. The relaxed modes do not (EXP-0050): a data port
 * write only takes the next entry, as in VBlank, and costs the 68000 no
 * time.
 */
static void test_fifo_timing_by_mode(void) {
    assert(fifo_burst(M68K_TIMING_EXACT) > 0u);
    assert(fifo_burst(M68K_TIMING_BULK) == 0u);
    assert(fifo_burst(M68K_TIMING_TRANSFER) == 0u);
}

static void test_native_quick_write16(void) {
    md_system_t *sys = calloc(1, sizeof(*sys));
    assert(sys != NULL);
    memset(g_vram, 0, sizeof(g_vram));
    md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
    md_system_set_timing(sys, M68K_TIMING_TRANSFER);
    assert(sys->cpu.bus.quick_write16 != NULL);

    /* Control address write + data words through nat_w32 / nat_w16. */
    nat_w16(&sys->cpu, 0xC00004u, 0x8F02u); /* reg 15 = 2 (declined by quick_write16) */
    nat_w32(&sys->cpu, 0xC00004u, 0x50000000u); /* VRAM write at 0x1000 */
    nat_w16(&sys->cpu, 0xC00000u, 0x1234u);
    nat_w32(&sys->cpu, 0xC00000u, 0x56789ABCu);
    assert(g_vram[0x1000u] == 0x12u && g_vram[0x1001u] == 0x34u);
    assert(g_vram[0x1002u] == 0x56u && g_vram[0x1003u] == 0x78u);
    assert(g_vram[0x1004u] == 0x9Au && g_vram[0x1005u] == 0xBCu);
    assert(sys->vdp.addr == 0x1006u);
    assert(!sys->cpu.io_long_move);
    free(sys);
}

/*
 * A 68000 read of Z80 RAM $1FF6 answers with the DAC model's flag once a
 * request has reached the driver (EXP-0061), and the 68000's hold on the
 * Z80 bus reaches the model.
 */
static void test_z80_driver_flag(void) {
    md_system_t *sys = calloc(1, sizeof(*sys));
    assert(sys != NULL);
    md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
    m68k_bus_t *bus = &sys->cpu.bus;
    bus->write16(bus->bus_ctx, 0xA11200u, 0x0100u); /* Z80 out of reset */
    /* Index 5 in the first game's table at $019B: 18 bytes at $0400, delay 1. */
    static const uint8_t entry[5] = { 0x00, 0x04, 18u, 0x00, 0x01 };
    for (unsigned i = 0u; i < 5u; i++) {
        bus->write8(bus->bus_ctx, 0xA00000u + 0x019Bu + 25u + i, entry[i]);
    }
    for (unsigned i = 0u; i < 18u; i++) {
        bus->write8(bus->bus_ctx, 0xA00400u + i, (uint8_t)(i < 16u ? i + 1u : 0x11u));
    }
    bus->write8(bus->bus_ctx, 0xA01FF6u, 0x5Au);
    assert(bus->read8(bus->bus_ctx, 0xA01FF6u) == 0x5Au); /* Z80 RAM until a request */
    bus->write16(bus->bus_ctx, 0xA11100u, 0x0100u);
    assert(sys->dac.held);
    bus->write8(bus->bus_ctx, 0xA01FFFu, 0x86u);
    assert(bus->read8(bus->bus_ctx, 0xA01FF6u) == 5u);
    bus->write16(bus->bus_ctx, 0xA11100u, 0x0000u);
    assert(!sys->dac.held);
    /* A Z80 reset hands the byte back to Z80 RAM. */
    bus->write16(bus->bus_ctx, 0xA11200u, 0x0000u);
    assert(!sys->dac.flag_live);
    free(sys);
}

int main(void) {
    test_fifo_timing_by_mode();
    test_z80_driver_flag();
    test_native_quick_write16();
    puts("test_md_bus: ok");
    return 0;
}
