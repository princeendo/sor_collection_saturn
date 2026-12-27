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

/* The 68000's clock runs on by n cycles. */
static void pass(md_system_t *sys, uint32_t n) { sys->cycle_base -= n; }

/* n reads of a pad with TH high, low, high..., 20 cycles apart. */
static void read_pad(md_system_t *sys, uint32_t port, uint8_t *out, unsigned n) {
    m68k_bus_t *bus = &sys->cpu.bus;
    for (unsigned i = 0u; i < n; i++) {
        pass(sys, 20u);
        bus->write8(bus->bus_ctx, 0xA10003u + 2u * port, (i & 1u) != 0u ? 0x00u : 0x40u);
        out[i] = bus->read8(bus->bus_ctx, 0xA10003u + 2u * port) & 0x7Fu;
    }
}

/* A six-button pad's answers over four falls of TH, a three-button pad's,
 * the count's restart after a pause, and what makes a console European. */
static void test_pads_and_region(void) {
    md_system_t *sys = calloc(1, sizeof(*sys));
    assert(sys != NULL);
    md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
    m68k_bus_t *bus = &sys->cpu.bus;
    for (uint8_t port = 0u; port < 2u; port++) {
        sys->six_button = false;
        bus->write8(bus->bus_ctx, 0xA10009u + 2u * port, 0x40u);
        md_system_set_pad(sys, port, MD_BTN_UP | MD_BTN_A | MD_BTN_C | MD_BTN_X | MD_BTN_MODE);
        md_system_set_pad(sys, 1u - port, MD_BTN_LEFT);
        uint8_t got[17];
        read_pad(sys, port, got, 9u);
        static const uint8_t three[9] = { 0x5Eu, 0x22u, 0x5Eu, 0x22u, 0x5Eu, 0x22u, 0x5Eu, 0x22u, 0x5Eu };
        assert(memcmp(got, three, sizeof three) == 0);
        sys->six_button = true;
        pass(sys, 12000u); /* over 1.5 ms: the count starts at 0 */
        static const uint8_t six[9] = { 0x5Eu, 0x22u, 0x5Eu, 0x22u, 0x5Eu, 0x20u, 0x53u, 0x2Fu, 0x5Eu };
        read_pad(sys, port, got, 17u); /* and again from the fifth fall on */
        assert(memcmp(got, six, sizeof six) == 0 && memcmp(got + 8, six, sizeof six) == 0);
        /* Two falls, a pause under 1.5 ms: the third fall is next. */
        pass(sys, 12000u);
        read_pad(sys, port, got, 5u);
        pass(sys, 11000u);
        read_pad(sys, port, got, 4u);
        assert(memcmp(got, six + 4, 4u) == 0);
        /* The pause runs from the last move of TH, a rise too. */
        pass(sys, 12000u);
        read_pad(sys, port, got, 4u);
        pass(sys, 8000u);
        read_pad(sys, port, got, 1u);
        pass(sys, 8000u);
        read_pad(sys, port, got, 4u);
        assert(memcmp(got, six + 4, 4u) == 0);
        /* Over 1.5 ms: the count starts again. */
        pass(sys, 12000u);
        read_pad(sys, port, got, 9u);
        assert(memcmp(got, six, sizeof six) == 0);
        /* The third fall's bits 0 to 3, low when held. */
        static const struct { uint16_t button; uint8_t bits; } extra[] = {
            { MD_BTN_Z, 0x7Eu }, { MD_BTN_Y, 0x7Du }, { MD_BTN_X, 0x7Bu }, { MD_BTN_MODE, 0x77u },
        };
        for (size_t i = 0; i < sizeof extra / sizeof extra[0]; i++) {
            md_system_set_pad(sys, port, extra[i].button);
            pass(sys, 12000u);
            read_pad(sys, port, got, 7u);
            assert(got[6] == extra[i].bits);
        }
        /* TH moved by the control port, data 0: high as an input, low as an output. */
        md_system_set_pad(sys, port, MD_BTN_UP | MD_BTN_A | MD_BTN_C | MD_BTN_X | MD_BTN_MODE);
        bus->write8(bus->bus_ctx, 0xA10003u + 2u * port, 0x00u);
        pass(sys, 12000u);
        for (unsigned i = 0u; i < 9u; i++) {
            pass(sys, 20u);
            bus->write8(bus->bus_ctx, 0xA10009u + 2u * port, (i & 1u) != 0u ? 0x40u : 0x00u);
            assert((bus->read8(bus->bus_ctx, 0xA10003u + 2u * port) & 0x7Fu) == six[i]);
        }
    }

    assert((bus->read16(bus->bus_ctx, 0xC00004u) & 1u) == 0u);
    md_system_set_pal(sys);
    assert(bus->read8(bus->bus_ctx, 0xA10001u) == 0xE0u);
    assert((bus->read16(bus->bus_ctx, 0xC00004u) & 1u) == 1u);
    free(sys);
}

int main(void) {
    test_pads_and_region();
    test_fifo_timing_by_mode();
    test_z80_driver_flag();
    test_native_quick_write16();
    puts("test_md_bus: ok");
    return 0;
}
