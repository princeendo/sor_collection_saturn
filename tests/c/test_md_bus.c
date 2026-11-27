/* Bus-level timing of the Mega Drive system model (synthetic data only). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "md_bus.h"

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

int main(void) {
    test_fifo_timing_by_mode();
    puts("test_md_bus: ok");
    return 0;
}
